# 04 - ESP32 LoRa-to-Wi-Fi Gateway & Live Web Dashboard

A LoRa-to-Wi-Fi gateway prototype using **two ESP32 boards** and **Ra-02 (SX1278)** modules. The remote transmitter node sends structured CSV telemetry packets (`NodeID,PacketID,Event,Uptime`) every 3 seconds and immediate `BTN_TOGGLE` events on button press. The receiver parses incoming LoRa packets and hosts a live web dashboard over Wi-Fi (with automatic AP hotspot fallback) showing real-time packet counts, RSSI, SNR, and LED control.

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

- `transmitter/transmitter.ino` — Sends periodic `HEARTBEAT` and instant `BTN_TOGGLE` CSV telemetry packets over LoRa.
- `receiver/receiver.ino` — Receives LoRa packets, toggles the indicator LED, and hosts an auto-updating HTML/JSON dashboard on port `80` (falls back to `ESP32-LoRa-Gateway` AP at `192.168.4.1` if Wi-Fi is unconfigured).
