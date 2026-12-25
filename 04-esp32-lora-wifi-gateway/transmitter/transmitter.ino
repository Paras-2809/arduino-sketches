#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Push Button Pin (GPIO 13 to GND)
#define BUTTON_PIN 13

// Match frequency with your Ra-02 module (e.g., 433E6)
#define LORA_FREQ  433E6

const String NODE_ID = "NODE01";

unsigned long lastHeartbeatMillis = 0;
const unsigned long heartbeatInterval = 3000; // 3 seconds
unsigned long packetCounter = 0;

int lastButtonState = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void sendTelemetryPacket(const String &eventType) {
  packetCounter++;
  unsigned long uptimeSec = millis() / 1000;

  // CSV format: NODE01,12,HEARTBEAT,36
  String payload = NODE_ID + "," + String(packetCounter) + "," + eventType + "," + String(uptimeSec);

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  Serial.print("[TX] Sent -> ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting LoRa Remote Telemetry Node...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  Serial.println("Transmitter Ready! Sending periodic telemetry & button events.");
}

void loop() {
  // 1. Check Push Button for instant event packet
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;
      if (stableButtonState == LOW) {
        sendTelemetryPacket("BTN_TOGGLE");
      }
    }
  }
  lastButtonState = reading;

  // 2. Send periodic heartbeat telemetry every 3 seconds
  if (millis() - lastHeartbeatMillis >= heartbeatInterval) {
    lastHeartbeatMillis = millis();
    sendTelemetryPacket("HEARTBEAT");
  }
}
