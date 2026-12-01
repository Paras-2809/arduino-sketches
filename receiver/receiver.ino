#include <SPI.h>
#include <LoRa.h>

// LoRa SPI & control pins matching your wiring
#define LORA_NSS  5
#define LORA_RST  4
#define LORA_DIO0 26

// LED pin (positive via resistor to GPIO 13, negative to GND)
#define LED_PIN   13

// Must match the transmitter frequency
#define LORA_FREQ 433E6

bool ledState = false;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  SPI.begin(18, 19, 23, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  Serial.println("Starting ESP32 LoRa Receiver...");
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring and frequency.");
    while (true);
  }

  Serial.println("LoRa Receiver ready. Waiting for packets...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    incoming.trim();

    Serial.print("Received: '");
    Serial.print(incoming);
    Serial.print("' | RSSI: ");
    Serial.println(LoRa.packetRssi());

    if (incoming == "TOGGLE") {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      Serial.print("LED State: ");
      Serial.println(ledState ? "ON" : "OFF");
    }
  }
}
