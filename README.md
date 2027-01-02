# Arduino & ESP32 Sketches

A collection of Arduino and ESP32 sketches, module tests, and mini embedded prototypes updated regularly.

## Projects & Tasks Index

| # | Project Folder | Hardware Used | Description |
| :--- | :--- | :--- | :--- |
| 01 | [01-esp32-lora-led-control](./01-esp32-lora-led-control) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | Wireless push-button transmitter to toggle an LED on the receiver |
| 02 | [02-esp32-lora-heartbeat-rssi](./02-esp32-lora-heartbeat-rssi) | 2x ESP32, 2x Ra-02 LoRa | Periodic heartbeat packet sender with RSSI and SNR signal monitor |
| 03 | [03-esp32-lora-two-way-ack](./03-esp32-lora-two-way-ack) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | Two-way LoRa LED toggle with ACK confirmation, round-trip time, and timeout check |
| 04 | [04-esp32-lora-wifi-gateway](./04-esp32-lora-wifi-gateway) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | LoRa-to-Wi-Fi gateway hosting a live web dashboard for remote telemetry, RSSI/SNR, and LED control |
| 05 | [05-esp32-lora-secure-network](./05-esp32-lora-secure-network) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | Addressed LoRa communication with private SyncWord, hardware CRC, and rolling keyed packet signature |
| 06 | [06-esp32-lora-deep-sleep-node](./06-esp32-lora-deep-sleep-node) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | Deep-sleep LoRa node with dual wakeup (RTC timer + GPIO 13 button interrupt) and persistent RTC packet counter |
| 07 | [07-esp32-lora-github-logger](./07-esp32-lora-github-logger) | 2x ESP32, 2x Ra-02 LoRa, Button, LED | LoRa-to-GitHub REST API logger that pushes NTP-timestamped JSON telemetry snapshots to a GitHub repository |
## How to Use

1. Click any project folder in the table above to view its wiring diagram/pinout and instructions.
2. Open the `.ino` sketch inside the Arduino IDE, select your board and COM port, and upload.
