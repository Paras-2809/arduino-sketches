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

// Match frequency & SyncWord with Receiver (e.g., 433E6)
#define LORA_FREQ  433E6
#define SYNC_WORD  0xF3

const String NODE_ID = "NODE01";

unsigned long lastHeartbeatMillis = 0;
const unsigned long heartbeatInterval = 5000; // 5 seconds
unsigned long packetCounter = 0;

int lastButtonState = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void sendPacket(const String &eventType) {
  packetCounter++;
  unsigned long uptimeSec = millis() / 1000;

  // CSV format: NODE01,15,BTN_TOGGLE,75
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

  Serial.println("Starting LoRa Remote Node (GitHub Logger Source)...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("Transmitter Ready! Press button for instant GitHub cloud sync.");
}

void loop() {
  // 1. Instant button event
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;
      if (stableButtonState == LOW) {
        sendPacket("BTN_TOGGLE");
      }
    }
  }
  lastButtonState = reading;

  // 2. Periodic local telemetry every 5 seconds
  if (millis() - lastHeartbeatMillis >= heartbeatInterval) {
    lastHeartbeatMillis = millis();
    sendPacket("HEARTBEAT");
  }
}
