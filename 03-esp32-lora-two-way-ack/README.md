# 03 - ESP32 LoRa Two-Way Control with ACK & Timeout

A bidirectional (half-duplex) LoRa communication sketch using **two ESP32 boards** and **Ra-02 (SX1278)** modules. Pressing the push button on the transmitter sends a `TOGGLE` command and waits for an acknowledgment (`ACK:LED_ON` or `ACK:LED_OFF`) from the receiver, reporting round-trip time (ms) and RSSI or flagging a timeout if no response arrives within 1 second.

## Pin Connections

### LoRa Ra-02 to ESP32 (Both Nodes)

| LoRa Pin | ESP32 Pin |
| :--- | :--- |
| `3.3V` | `3.3V` |
| `GND` | `GND` |
| `NSS` | `GPIO 5` |
| `MOSI` | `GPIO 23` |
| `MISO` | `GPIO 19` |
| `SCK` | `GPIO 18` |
| `RST` | `GPIO 4` |
| `DIO0` | `GPIO 26` |

### Peripherals

- **Transmitter Push Button:** `GPIO 13` to `GND` (`INPUT_PULLUP`)
- **Receiver LED:** Anode to `GPIO 13` (via 220Ω–330Ω resistor), Cathode to `GND`

## Files

- `transmitter/transmitter.ino` — Sends `TOGGLE` on button press and listens for `ACK` with a 1000 ms timeout.
- `receiver/receiver.ino` — Toggles LED on `GPIO 13` and transmits back the updated LED state (`ACK:LED_ON` / `ACK:LED_OFF`).
