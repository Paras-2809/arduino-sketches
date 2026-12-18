#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Push Button Pin (connected between GPIO 13 and GND)
#define BUTTON_PIN 13

// Match frequency with your Ra-02 module (e.g., 433E6)
#define LORA_FREQ  433E6

int lastButtonState = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

bool waitingForAck = false;
unsigned long ackWaitStart = 0;
const unsigned long ackTimeout = 1000; // 1 second timeout

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting LoRa Two-Way Transmitter (Controller)...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  Serial.println("Ready! Press the button to toggle remote LED and wait for ACK.");
}

void loop() {
  // 1. Read Push Button with Debounce
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;

      // Send command only on button press and when not already waiting for ACK
      if (stableButtonState == LOW && !waitingForAck) {
        Serial.println("\n[TX] Button Pressed -> Sending: TOGGLE");

        LoRa.beginPacket();
        LoRa.print("TOGGLE");
        LoRa.endPacket();

        ackWaitStart = millis();
        waitingForAck = true;
      }
    }
  }
  lastButtonState = reading;

  // 2. Listen for ACK from Receiver
  if (waitingForAck) {
    int packetSize = LoRa.parsePacket();
    if (packetSize) {
      String reply = "";
      while (LoRa.available()) {
        reply += (char)LoRa.read();
      }
      reply.trim();

      if (reply.startsWith("ACK:")) {
        unsigned long rtt = millis() - ackWaitStart;
        Serial.print("[RX] Confirmation: ");
        Serial.print(reply);
        Serial.print(" | Round-Trip: ");
        Serial.print(rtt);
        Serial.print(" ms | RSSI: ");
        Serial.print(LoRa.packetRssi());
        Serial.println(" dBm");

        waitingForAck = false;
      }
    } else if (millis() - ackWaitStart >= ackTimeout) {
      Serial.println("[TIMEOUT] No ACK from Receiver! Check power or range.");
      waitingForAck = false;
    }
  }
}
