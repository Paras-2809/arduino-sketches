#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// External LED Pin
#define LED_PIN    13

// Must match Transmitter frequency & SyncWord
#define LORA_FREQ  433E6
#define SYNC_WORD  0xF3

bool ledState = false;
uint32_t lastWakeCount = 0;
uint32_t missedPackets = 0;

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting LoRa Always-On Base Receiver...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("Receiver Ready! Waiting for Deep-Sleep Node packets...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize == 0) return;

  String incoming = "";
  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }
  incoming.trim();

  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  // Parse CSV: NODE01,4,BTN_WAKE
  int c1 = incoming.indexOf(',');
  int c2 = incoming.indexOf(',', c1 + 1);

  if (c1 > 0 && c2 > c1) {
    String nodeId = incoming.substring(0, c1);
    uint32_t wakeCount = (uint32_t)incoming.substring(c1 + 1, c2).toInt();
    String wakeEvent = incoming.substring(c2 + 1);

    if (wakeEvent == "COLD_BOOT") {
      missedPackets = 0;
    } else if (lastWakeCount > 0 && wakeCount > lastWakeCount + 1) {
      missedPackets += (wakeCount - lastWakeCount - 1);
    }
    lastWakeCount = wakeCount;

    Serial.print("[RX] Node: ");
    Serial.print(nodeId);
    Serial.print(" | Wake #: ");
    Serial.print(wakeCount);
    Serial.print(" | Event: ");
    Serial.print(wakeEvent);
    Serial.print(" | Missed: ");
    Serial.print(missedPackets);
    Serial.print(" | RSSI: ");
    Serial.print(rssi);
    Serial.print(" dBm | SNR: ");
    Serial.print(snr, 1);
    Serial.println(" dB");

    // Toggle LED only when remote node woke from physical button press
    if (wakeEvent == "BTN_WAKE") {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      Serial.print("  -> Button Wake Alert! LED State: ");
      Serial.println(ledState ? "ON" : "OFF");
    }
  } else {
    Serial.print("[RX Raw] ");
    Serial.println(incoming);
  }
}
