# 07 - ESP32 LoRa-to-GitHub Cloud Telemetry Logger

An IoT cloud-logging sketch using **two ESP32 boards** and **Ra-02 (SX1278)** modules. The receiver listens for LoRa CSV telemetry packets, syncs time via NTP (`IST`), and updates a JSON snapshot (`logs/lora_status.json`) directly inside a GitHub repository over HTTPS using the **GitHub Contents REST API**. To prevent commit spam and API rate-limiting, uploads occur on `BTN_TOGGLE` events (with a 15-second cooldown) and every 5 minutes.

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

## Setup

1. Copy `receiver/secrets.example.h` to `receiver/secrets.h` locally and fill in your Wi-Fi credentials, target repository details, and a **Fine-Grained GitHub Personal Access Token** (`Contents: Read and write` scoped to the target logs repository).
2. Keep `secrets.h` local only—do not commit real tokens to a public repository.
3. Upload `transmitter.ino` and `receiver.ino` to their respective ESP32 boards. Press the transmitter button (or send `'u'` in the receiver Serial Monitor) to trigger an immediate GitHub JSON update.

## Files

- `transmitter/transmitter.ino` — Sends periodic `HEARTBEAT` and button-triggered `BTN_TOGGLE` CSV packets over LoRa.
- `receiver/receiver.ino` — Parses LoRa telemetry, toggles the LED, fetches the existing blob `sha`, Base64-encodes the JSON payload, and sends an HTTPS `PUT` request to GitHub.
- `receiver/secrets.example.h` — Credential template for Wi-Fi and GitHub REST API settings.
