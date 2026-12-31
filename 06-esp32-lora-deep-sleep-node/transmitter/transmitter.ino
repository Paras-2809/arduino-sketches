#include <SPI.h>
#include <LoRa.h>
#include "esp_sleep.h"
#include "driver/rtc_io.h"

// LoRa SPI & Control Pins
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_NSS   5
#define LORA_RST   4
#define LORA_DIO0  26

// Push Button Pin (GPIO 13 is an RTC GPIO on ESP32)
#define BUTTON_PIN      13
#define BUTTON_RTC_GPIO GPIO_NUM_13

// Match frequency & SyncWord with Receiver (e.g., 433E6)
#define LORA_FREQ  433E6
#define SYNC_WORD  0xF3

// Timer wakeup interval: 15s for quick testing (increase to 300ULL for 5-min battery use)
#define SLEEP_DURATION_SEC 15ULL

const String NODE_ID = "NODE01";

// Stored in RTC Slow Memory so the counter survives Deep Sleep reboots
RTC_DATA_ATTR uint32_t bootCount = 0;

String getWakeupEvent() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  switch (cause) {
    case ESP_SLEEP_WAKEUP_EXT0:
      return "BTN_WAKE";
    case ESP_SLEEP_WAKEUP_TIMER:
      return "TIMER_WAKE";
    default:
      return "COLD_BOOT";
  }
}

void enterDeepSleep() {
  // Put Ra-02 (SX1278) radio into sleep mode before cutting ESP32 active power
  LoRa.sleep();
  SPI.end();

  // Keep RTC internal pull-up active on GPIO 13 during Deep Sleep
  rtc_gpio_pullup_en(BUTTON_RTC_GPIO);
  rtc_gpio_pulldown_dis(BUTTON_RTC_GPIO);

  // Wake up on LOW level (button pressed to GND) OR periodic timer
  esp_sleep_enable_ext0_wakeup(BUTTON_RTC_GPIO, 0);
  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SEC * 1000000ULL);

  Serial.print("[SLEEP] Going to Deep Sleep for ");
  Serial.print((unsigned long)SLEEP_DURATION_SEC);
  Serial.println("s (or press button on GPIO 13 to wake instantly)...");
  Serial.flush();

  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  delay(50);

  // Hand GPIO 13 back from RTC controller to digital GPIO matrix after wake
  rtc_gpio_deinit(BUTTON_RTC_GPIO);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  bootCount++;
  String wakeEvent = getWakeupEvent();

  Serial.println("\n--- ESP32 Node Woke Up ---");
  Serial.print("Wake Cycle #: ");
  Serial.print(bootCount);
  Serial.print(" | Wake Reason: ");
  Serial.println(wakeEvent);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed! Check wiring/frequency. Retrying next wake cycle.");
    delay(100);
    enterDeepSleep();
  }

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.enableCrc();

  // CSV Payload: NODE01,4,BTN_WAKE
  String payload = NODE_ID + "," + String(bootCount) + "," + wakeEvent;

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  Serial.print("[TX] Sent -> ");
  Serial.println(payload);

  // Wait for button release so a held button does not immediately re-trigger EXT0 wake
  if (digitalRead(BUTTON_PIN) == LOW) {
    Serial.println("Waiting for button release...");
    while (digitalRead(BUTTON_PIN) == LOW) {
      delay(10);
    }
    delay(50);
  }

  enterDeepSleep();
}

void loop() {
  // Not used: ESP32 enters Deep Sleep at the end of setup()
}
