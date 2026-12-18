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

// Must match Transmitter frequency
#define LORA_FREQ  433E6

bool ledState = false;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting LoRa Two-Way Receiver (Responder)...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  Serial.println("Ready! Waiting for TOGGLE commands...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    incoming.trim();

    Serial.print("\n[RX] Command: ");
    Serial.print(incoming);
    Serial.print(" | RSSI: ");
    Serial.print(LoRa.packetRssi());
    Serial.println(" dBm");

    if (incoming == "TOGGLE") {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);

      String ackMessage = ledState ? "ACK:LED_ON" : "ACK:LED_OFF";

      // Short delay so Transmitter switches cleanly from TX to RX mode
      delay(30);

      LoRa.beginPacket();
      LoRa.print(ackMessage);
      LoRa.endPacket();

      Serial.print("[TX] Sent Reply -> ");
      Serial.println(ackMessage);
    }
  }
}
