#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include "mbedtls/base64.h"
#include "secrets.h"

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Receiver LED Pin
#define LED_PIN    13

// Must match Transmitter frequency & SyncWord
#define LORA_FREQ  433E6
#define SYNC_WORD  0xF3

// GitHub Sync Timers (Avoid commit spam & API rate limits)
const unsigned long PERIODIC_SYNC_MS = 300000; // 5 minutes
const unsigned long MIN_COOLDOWN_MS  = 15000;  // 15s minimum gap between event commits

unsigned long lastGitHubSyncMillis = 0;
bool pendingEventSync = false;
bool ledState = false;

// Latest LoRa Telemetry State
String lastNodeId = "NONE";
unsigned long lastNodePkt = 0;
String lastEvent = "BOOT";
unsigned long lastNodeUptime = 0;
int lastRssi = 0;
float lastSnr = 0.0;
unsigned long totalRxPackets = 0;

String base64Encode(const String &input) {
  size_t outLen = 0;
  size_t bufLen = ((input.length() + 2) / 3) * 4 + 4;
  unsigned char *outBuf = new unsigned char[bufLen];

  int res = mbedtls_base64_encode(
    outBuf, bufLen, &outLen,
    (const unsigned char *)input.c_str(), input.length()
  );

  String encoded = "";
  if (res == 0) {
    outBuf[outLen] = '\0';
    encoded = String((char *)outBuf);
  }
  delete[] outBuf;
  return encoded;
}

String getFormattedTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 200)) {
    return "uptime_" + String(millis() / 1000) + "s";
  }
  char buf[32];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S IST", &timeinfo);
  return String(buf);
}

String extractSha(const String &json) {
  int keyIdx = json.indexOf("\"sha\"");
  if (keyIdx == -1) return "";
  int colonIdx = json.indexOf(':', keyIdx + 5);
  if (colonIdx == -1) return "";
  int startQuote = json.indexOf('"', colonIdx + 1);
  if (startQuote == -1) return "";
  int endQuote = json.indexOf('"', startQuote + 1);
  if (endQuote == -1) return "";
  return json.substring(startQuote + 1, endQuote);
}

bool pushSnapshotToGitHub(const String &triggerReason) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[GitHub] Wi-Fi disconnected! Reconnecting...");
    WiFi.reconnect();
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Hobbyist TLS mode; use setCACert() for strict production verification

  String baseUrl = "https://api.github.com/repos/" + String(GITHUB_OWNER) + "/" +
                   String(GITHUB_REPO) + "/contents/" + String(GITHUB_FILE_PATH);

  // Step 1: GET existing file SHA (returns 404 if file does not exist yet)
  String existingSha = "";
  {
    HTTPClient http;
    String getUrl = baseUrl + "?ref=" + String(GITHUB_BRANCH);
    if (http.begin(client, getUrl)) {
      http.addHeader("User-Agent", "ESP32-LoRa-Logger");
      http.addHeader("Accept", "application/vnd.github+json");
      http.addHeader("Authorization", "Bearer " + String(GITHUB_TOKEN));
      http.addHeader("X-GitHub-Api-Version", "2022-11-28");

      int getCode = http.GET();
      if (getCode == 200) {
        existingSha = extractSha(http.getString());
      } else if (getCode != 404) {
        Serial.print("[GitHub] GET SHA warning, HTTP code: ");
        Serial.println(getCode);
      }
      http.end();
    }
  }

  // Step 2: Build clean JSON content for logs/lora_status.json
  String timestamp = getFormattedTimestamp();
  String fileJson = "{\n";
  fileJson += "  \"node_id\": \"" + lastNodeId + "\",\n";
  fileJson += "  \"node_packet_id\": " + String(lastNodePkt) + ",\n";
  fileJson += "  \"last_event\": \"" + lastEvent + "\",\n";
  fileJson += "  \"led_state\": \"" + String(ledState ? "ON" : "OFF") + "\",\n";
  fileJson += "  \"rssi_dbm\": " + String(lastRssi) + ",\n";
  fileJson += "  \"snr_db\": " + String(lastSnr, 1) + ",\n";
  fileJson += "  \"node_uptime_sec\": " + String(lastNodeUptime) + ",\n";
  fileJson += "  \"gateway_total_rx\": " + String(totalRxPackets) + ",\n";
  fileJson += "  \"sync_trigger\": \"" + triggerReason + "\",\n";
  fileJson += "  \"updated_at\": \"" + timestamp + "\"\n";
  fileJson += "}\n";

  String encodedContent = base64Encode(fileJson);
  String commitMsg = "LoRa sync [" + triggerReason + "] pkt #" + String(lastNodePkt);

  // Step 3: PUT Base64 content to GitHub REST API
  String putBody = "{";
  putBody += "\"message\":\"" + commitMsg + "\",";
  putBody += "\"branch\":\"" + String(GITHUB_BRANCH) + "\",";
  if (existingSha.length() > 0) {
    putBody += "\"sha\":\"" + existingSha + "\",";
  }
  putBody += "\"content\":\"" + encodedContent + "\"";
  putBody += "}";

  bool success = false;
  {
    HTTPClient http;
    if (http.begin(client, baseUrl)) {
      http.addHeader("User-Agent", "ESP32-LoRa-Logger");
      http.addHeader("Accept", "application/vnd.github+json");
      http.addHeader("Authorization", "Bearer " + String(GITHUB_TOKEN));
      http.addHeader("X-GitHub-Api-Version", "2022-11-28");
      http.addHeader("Content-Type", "application/json");

      Serial.print("[GitHub] Uploading snapshot (");
      Serial.print(triggerReason);
      Serial.println(")...");

      int putCode = http.PUT(putBody);
      if (putCode == 200 || putCode == 201) {
        Serial.print("[GitHub] Success! HTTP ");
        Serial.print(putCode);
        Serial.print(" | Updated: ");
        Serial.println(GITHUB_FILE_PATH);
        success = true;
      } else {
        Serial.print("[GitHub] Failed! HTTP ");
        Serial.println(putCode);
        Serial.println(http.getString());
      }
      http.end();
    }
  }
  return success;
}

void connectWiFiAndTime() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to Wi-Fi");

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi Connected! IP: ");
    Serial.println(WiFi.localIP());
    // IST Offset: UTC + 5:30 (19800 seconds)
    configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
  } else {
    Serial.println("Wi-Fi connection timed out! Check secrets.h credentials.");
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting ESP32 LoRa-to-GitHub Cloud Logger...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  connectWiFiAndTime();
  Serial.println("Ready! Listening for LoRa packets (Type 'u' in Serial to force GitHub upload).");
}

void loop() {
  // 1. Receive and parse LoRa CSV packet
  int packetSize = LoRa.parsePacket();
  if (packetSize > 0) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    incoming.trim();

    totalRxPackets++;
    lastRssi = LoRa.packetRssi();
    lastSnr = LoRa.packetSnr();

    int c1 = incoming.indexOf(',');
    int c2 = incoming.indexOf(',', c1 + 1);
    int c3 = incoming.indexOf(',', c2 + 1);

    if (c1 > 0 && c2 > c1 && c3 > c2) {
      lastNodeId = incoming.substring(0, c1);
      lastNodePkt = (unsigned long)incoming.substring(c1 + 1, c2).toInt();
      lastEvent = incoming.substring(c2 + 1, c3);
      lastNodeUptime = (unsigned long)incoming.substring(c3 + 1).toInt();
    }

    Serial.print("[LoRa RX] ");
    Serial.print(incoming);
    Serial.print(" | RSSI: ");
    Serial.print(lastRssi);
    Serial.println(" dBm");

    if (lastEvent == "BTN_TOGGLE") {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      pendingEventSync = true;
    }
  }

  unsigned long now = millis();

  // 2. Event-triggered GitHub upload (with 15s cooldown)
  if (pendingEventSync && (lastGitHubSyncMillis == 0 || (now - lastGitHubSyncMillis >= MIN_COOLDOWN_MS))) {
    pendingEventSync = false;
    if (pushSnapshotToGitHub("BTN_TOGGLE")) {
      lastGitHubSyncMillis = millis();
    }
  }

  // 3. Periodic 5-minute GitHub upload
  if (totalRxPackets > 0 && (now - lastGitHubSyncMillis >= PERIODIC_SYNC_MS)) {
    if (pushSnapshotToGitHub("PERIODIC_5MIN")) {
      lastGitHubSyncMillis = millis();
    }
  }

  // 4. Manual Serial test trigger ('u')
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'u' || c == 'U') {
      if (pushSnapshotToGitHub("MANUAL_TEST")) {
        lastGitHubSyncMillis = millis();
      }
    }
  }
}
