# ESP32 LoRa Heartbeat & RSSI Signal Monitor

A periodic LoRa communication test between two ESP32 boards using Ra-02 (SX1278) modules. The transmitter sends a non-blocking counter packet (`Ping #N`) every 2 seconds, while the receiver logs incoming packets along with **RSSI (dBm)** and **SNR (dB)** to monitor link quality and packet drops.

## Pin Connections (Both Boards)

| LoRa (Ra-02) | ESP32 Pin |
| :--- | :--- |
| `3.3V` | `3.3V` |
| `GND` | `GND` |
| `NSS` | `GPIO 5` |
| `MOSI` | `GPIO 23` |
| `MISO` | `GPIO 19` |
| `SCK` | `GPIO 18` |
| `RST` | `GPIO 4` |
| `DIO0` | `GPIO 26` |

## Files

- `transmitter/transmitter.ino` — Sends `Ping #<count>` every 2 seconds using `millis()`.
- `receiver/receiver.ino` — Prints received packet count, payload, RSSI, and SNR at `115200` baud.
