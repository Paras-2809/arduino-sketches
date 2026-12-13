#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Apne Ra-02 module ki frequency rakhein (jaise 433E6)
#define LORA_FREQ  433E6

unsigned long previousMillis = 0;
const unsigned long interval = 2000; // 2000 ms = 2 seconds
unsigned long packetCounter = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting LoRa Heartbeat Transmitter...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Wiring aur frequency check karein.");
    while (true);
  }

  Serial.println("LoRa Transmitter Ready!");
}

void loop() {
  unsigned long currentMillis = millis();

  // Har 2 second baad packet bhejein
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    packetCounter++;

    String message = "Ping #" + String(packetCounter);

    Serial.print("Sending -> ");
    Serial.println(message);

    LoRa.beginPacket();
    LoRa.print(message);
    LoRa.endPacket();
  }
}
