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

// Network & Security Configuration (Must match Receiver)
const byte SYNC_WORD      = 0xF3;          // Private network sync word (avoid 0x34 LoRaWAN public)
const byte LOCAL_ADDRESS  = 0x01;          // Transmitter Node ID
const byte TARGET_ADDRESS = 0x02;          // Receiver Node ID
const String SECRET_KEY   = "MY_LORA_KEY"; // Change this shared secret key for your setup

byte msgCount = 0;

int lastButtonState = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Lightweight 16-bit keyed checksum for educational packet verification
uint16_t computeSignature(byte dest, byte src, byte msgId, const String &cmd, const String &secret) {
  uint16_t hash = 0x5A5A;
  String combined = String(dest) + ":" + String(src) + ":" + String(msgId) + ":" + cmd + ":" + secret;
  for (unsigned int i = 0; i < combined.length(); i++) {
    hash = ((hash << 5) + hash) ^ (uint8_t)combined[i];
  }
  return hash;
}

void sendAddressedCommand(byte destAddr, const String &cmd, const String &keyToUse) {
  msgCount++;
  uint16_t sig = computeSignature(destAddr, LOCAL_ADDRESS, msgCount, cmd, keyToUse);

  char sigHex[5];
  snprintf(sigHex, sizeof(sigHex), "%04X", sig);

  // Payload format: TOGGLE|8F3A
  String payload = cmd + "|" + String(sigHex);

  LoRa.beginPacket();
  LoRa.write(destAddr);                 // Byte 0: Destination Address
  LoRa.write(LOCAL_ADDRESS);            // Byte 1: Sender Address
  LoRa.write(msgCount);                 // Byte 2: Rolling Message ID
  LoRa.write((byte)payload.length());   // Byte 3: Payload Length
  LoRa.print(payload);                  // Bytes 4..N: Command + Signature
  LoRa.endPacket();

  Serial.print("[TX] To: 0x");
  Serial.print(destAddr, HEX);
  Serial.print(" | From: 0x");
  Serial.print(LOCAL_ADDRESS, HEX);
  Serial.print(" | MsgID: ");
  Serial.print(msgCount);
  Serial.print(" | Payload: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting Secure Addressed LoRa Transmitter (Node 0x01)...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("Ready!");
  Serial.println("- Press Push Button: Send valid authenticated TOGGLE");
  Serial.println("- Type 'f' in Serial: Simulate attack with WRONG secret key");
  Serial.println("- Type 'w' in Serial: Send packet to WRONG address (0x09)");
}

void loop() {
  // 1. Physical Push Button -> Valid Authenticated Packet
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;
      if (stableButtonState == LOW) {
        sendAddressedCommand(TARGET_ADDRESS, "TOGGLE", SECRET_KEY);
      }
    }
  }
  lastButtonState = reading;

  // 2. Optional Serial Commands to Test Filtering & Rejection
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'f' || c == 'F') {
      Serial.println("\n[TEST] Sending packet with FAKE key...");
      sendAddressedCommand(TARGET_ADDRESS, "TOGGLE", "WRONG_KEY_999");
    } else if (c == 'w' || c == 'W') {
      Serial.println("\n[TEST] Sending packet to another Node (0x09)...");
      sendAddressedCommand(0x09, "TOGGLE", SECRET_KEY);
    }
  }
}
