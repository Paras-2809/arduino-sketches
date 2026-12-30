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

// Network & Security Configuration (Must match Transmitter)
const byte SYNC_WORD         = 0xF3;
const byte LOCAL_ADDRESS     = 0x02;          // Receiver Node ID
const byte BROADCAST_ADDRESS = 0xFF;          // Optional broadcast ID
const String SECRET_KEY      = "MY_LORA_KEY"; // Must match Transmitter SECRET_KEY

bool ledState = false;

uint16_t computeSignature(byte dest, byte src, byte msgId, const String &cmd, const String &secret) {
  uint16_t hash = 0x5A5A;
  String combined = String(dest) + ":" + String(src) + ":" + String(msgId) + ":" + cmd + ":" + secret;
  for (unsigned int i = 0; i < combined.length(); i++) {
    hash = ((hash << 5) + hash) ^ (uint8_t)combined[i];
  }
  return hash;
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting Secure Addressed LoRa Receiver (Node 0x02)...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  Serial.println("Receiver Ready! Filtering by SyncWord (0xF3), Address (0x02), and Signature.");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize == 0) return;

  // Minimum 4 header bytes required
  if (packetSize < 4) {
    while (LoRa.available()) LoRa.read();
    Serial.println("[DROP] Malformed packet (too short).");
    return;
  }

  // Read 4-byte binary header
  byte recipient      = LoRa.read();
  byte sender         = LoRa.read();
  byte incomingMsgId  = LoRa.read();
  byte incomingLength = LoRa.read();

  String incoming = "";
  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }

  // Check 1: Payload length integrity
  if (incomingLength != incoming.length()) {
    Serial.println("[DROP] Payload length mismatch!");
    return;
  }

  // Check 2: Node Address filtering
  if (recipient != LOCAL_ADDRESS && recipient != BROADCAST_ADDRESS) {
    Serial.print("[IGNORE] Packet intended for Node 0x");
    Serial.println(recipient, HEX);
    return;
  }

  // Check 3: Signature verification
  int sepIndex = incoming.indexOf('|');
  if (sepIndex == -1) {
    Serial.println("[REJECTED] Missing signature separator!");
    return;
  }

  String cmd   = incoming.substring(0, sepIndex);
  String rxSig = incoming.substring(sepIndex + 1);
  rxSig.trim();

  uint16_t expectedSig = computeSignature(recipient, sender, incomingMsgId, cmd, SECRET_KEY);
  char expectedHex[5];
  snprintf(expectedHex, sizeof(expectedHex), "%04X", expectedSig);

  if (!rxSig.equalsIgnoreCase(String(expectedHex))) {
    Serial.print("[REJECTED] Invalid signature from Node 0x");
    Serial.print(sender, HEX);
    Serial.print(" | Got: ");
    Serial.print(rxSig);
    Serial.print(", Expected: ");
    Serial.println(expectedHex);
    return;
  }

  // Packet Passed All Checks
  Serial.print("[VERIFIED] From: 0x");
  Serial.print(sender, HEX);
  Serial.print(" | MsgID: ");
  Serial.print(incomingMsgId);
  Serial.print(" | Cmd: ");
  Serial.print(cmd);
  Serial.print(" | RSSI: ");
  Serial.print(LoRa.packetRssi());
  Serial.println(" dBm");

  if (cmd == "TOGGLE") {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.print("-> LED State Updated: ");
    Serial.println(ledState ? "ON" : "OFF");
  }
}
