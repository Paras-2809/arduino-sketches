#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & control pins matching your wiring
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Push button pin (other leg connected to GND)
#define BUTTON_PIN 13

// Change frequency if your Ra-02 module uses another band (e.g., 433E6, 865E6, 915E6)
#define LORA_FREQ  433E6

int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Initialize SPI with ESP32 default pins (SCK=18, MISO=19, MOSI=23, SS=5)
  SPI.begin(18, 19, 23, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting ESP32 LoRa Transmitter...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  Serial.println("LoRa Transmitter ready. Press button to toggle LED.");
}

void loop() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    static int stableState = HIGH;
    if (reading != stableState) {
      stableState = reading;

      // Button pressed (active LOW with INPUT_PULLUP)
      if (stableState == LOW) {
        Serial.println("Button pressed -> Sending TOGGLE packet");
        LoRa.beginPacket();
        LoRa.print("TOGGLE");
        LoRa.endPacket();
      }
    }
  }

  lastButtonState = reading;
}
