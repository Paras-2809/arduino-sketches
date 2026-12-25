#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <WebServer.h>

// Replace with your Wi-Fi or Mobile Hotspot credentials when testing locally
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Receiver LED Pin
#define LED_PIN    13

// Must match Transmitter frequency
#define LORA_FREQ  433E6

WebServer server(80);

// Live Telemetry State
String lastNodeId = "--";
String lastPktId = "0";
String lastEvent = "Waiting...";
String lastTxUptime = "0";
int lastRssi = 0;
float lastSnr = 0.0;
unsigned long totalReceived = 0;
unsigned long lastRxMillis = 0;
bool ledState = false;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 LoRa Gateway</title>
  <style>
    body { font-family: Arial, sans-serif; background: #0f172a; color: #f8fafc; margin: 0; padding: 20px; }
    .container { max-width: 520px; margin: auto; }
    h2 { margin-bottom: 6px; color: #38bdf8; }
    .sub { color: #94a3b8; font-size: 0.9rem; margin-bottom: 18px; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
    .card { background: #1e293b; padding: 14px; border-radius: 10px; border: 1px solid #334155; }
    .label { color: #94a3b8; font-size: 0.8rem; margin-bottom: 4px; }
    .val { font-size: 1.25rem; font-weight: bold; }
    .btn { margin-top: 16px; width: 100%; padding: 12px; font-size: 1rem; font-weight: bold;
           background: #0284c7; color: white; border: none; border-radius: 8px; cursor: pointer; }
    .btn:active { background: #0369a1; }
  </style>
</head>
<body>
  <div class="container">
    <h2>ESP32 LoRa-WiFi Gateway</h2>
    <div class="sub">Live Telemetry Monitor (Auto-updates every 1s)</div>
    <div class="grid">
      <div class="card"><div class="label">Node ID</div><div class="val" id="node">--</div></div>
      <div class="card"><div class="label">Last Event</div><div class="val" id="event">--</div></div>
      <div class="card"><div class="label">Node Packet #</div><div class="val" id="pkt">0</div></div>
      <div class="card"><div class="label">Total Received</div><div class="val" id="rx">0</div></div>
      <div class="card"><div class="label">RSSI Signal</div><div class="val" id="rssi">-- dBm</div></div>
      <div class="card"><div class="label">SNR Quality</div><div class="val" id="snr">-- dB</div></div>
      <div class="card"><div class="label">Gateway LED</div><div class="val" id="led">OFF</div></div>
      <div class="card"><div class="label">Last Packet</div><div class="val" id="age">--</div></div>
    </div>
    <button class="btn" onclick="toggleLed()">Toggle Gateway LED</button>
  </div>
  <script>
    async function fetchStats() {
      try {
        const res = await fetch('/data');
        const d = await res.json();
        document.getElementById('node').textContent = d.node;
        document.getElementById('event').textContent = d.event;
        document.getElementById('pkt').textContent = d.pkt;
        document.getElementById('rx').textContent = d.totalRx;
        document.getElementById('rssi').textContent = d.totalRx > 0 ? d.rssi + ' dBm' : '--';
        document.getElementById('snr').textContent = d.totalRx > 0 ? d.snr + ' dB' : '--';
        document.getElementById('led').textContent = d.led;
        document.getElementById('age').textContent = d.totalRx > 0 ? d.ageSec + 's ago' : 'No data';
      } catch (e) {}
    }
    async function toggleLed() {
      await fetch('/toggle');
      fetchStats();
    }
    setInterval(fetchStats, 1000);
    fetchStats();
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleData() {
  unsigned long ageSec = (totalReceived == 0) ? 0 : (millis() - lastRxMillis) / 1000;
  String json = "{";
  json += "\"node\":\"" + lastNodeId + "\",";
  json += "\"pkt\":\"" + lastPktId + "\",";
  json += "\"event\":\"" + lastEvent + "\",";
  json += "\"uptime\":\"" + lastTxUptime + "\",";
  json += "\"rssi\":" + String(lastRssi) + ",";
  json += "\"snr\":" + String(lastSnr, 1) + ",";
  json += "\"led\":\"" + String(ledState ? "ON" : "OFF") + "\",";
  json += "\"totalRx\":" + String(totalReceived) + ",";
  json += "\"ageSec\":" + String(ageSec);
  json += "}";
  server.send(200, "application/json", json);
}

void handleToggle() {
  ledState = !ledState;
  digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  server.send(200, "text/plain", ledState ? "ON" : "OFF");
}

void setupWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to Wi-Fi");

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nWi-Fi Connected! Open Dashboard: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWi-Fi not found. Starting Hotspot: ESP32-LoRa-Gateway");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32-LoRa-Gateway");
    Serial.print("Connect phone/PC to 'ESP32-LoRa-Gateway' Wi-Fi and open: http://");
    Serial.println(WiFi.softAPIP());
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting ESP32 LoRa-to-WiFi Gateway...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  setupWiFi();

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/toggle", handleToggle);
  server.begin();

  Serial.println("HTTP Web Server started. Listening for LoRa packets...");
}

void loop() {
  server.handleClient();

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    incoming.trim();

    totalReceived++;
    lastRxMillis = millis();
    lastRssi = LoRa.packetRssi();
    lastSnr = LoRa.packetSnr();

    // Parse CSV: NODE01,12,HEARTBEAT,36
    int c1 = incoming.indexOf(',');
    int c2 = incoming.indexOf(',', c1 + 1);
    int c3 = incoming.indexOf(',', c2 + 1);

    if (c1 > 0 && c2 > c1 && c3 > c2) {
      lastNodeId = incoming.substring(0, c1);
      lastPktId = incoming.substring(c1 + 1, c2);
      lastEvent = incoming.substring(c2 + 1, c3);
      lastTxUptime = incoming.substring(c3 + 1);
    } else {
      lastEvent = incoming;
    }

    if (lastEvent == "BTN_TOGGLE") {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    }

    Serial.print("[LoRa RX] ");
    Serial.print(incoming);
    Serial.print(" | RSSI: ");
    Serial.print(lastRssi);
    Serial.println(" dBm");
  }
}
