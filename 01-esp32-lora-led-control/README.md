# ESP32 LoRa Wireless Push-Button & LED Control

A point-to-point wireless control project using **two ESP32 development boards** and **two LoRa (Ra-02) modules** to remotely toggle an LED on the receiver side when a push button is pressed on the transmitter side.

## Hardware Required

- **2x ESP32** Development Boards
- **2x LoRa Modules (Ra-02 / SX1278)** + antennas
- **1x Push Button**
- **1x LED** + current-limiting resistor (recommended, e.g., 220Ω–330Ω)
- **Jumper Wires** & Breadboard

## Pin Connections

### LoRa Module to ESP32 (Both Transmitter & Receiver)

| LoRa Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- |
| `3.3V` | `3.3V` | Use 3.3V only (do not feed 5V to LoRa module) |
| `GND` | `GND` | Common ground |
| `NSS` | `GPIO 5` | SPI Chip Select |
| `MOSI` | `GPIO 23` | SPI MOSI |
| `MISO` | `GPIO 19` | SPI MISO |
| `SCK` | `GPIO 18` | SPI SCK |
| `RST` | `GPIO 4` | LoRa Reset |
| `DIO0` | `GPIO 26` | LoRa DIO0 / IRQ |

### Controls & Indicators

- **Transmitter Push Button:** One leg to **GPIO 13**, other leg to **GND** (use `INPUT_PULLUP` in code).
- **Receiver LED:** Positive terminal (anode) to **GPIO 13** (via resistor), negative terminal (cathode) to **GND**.

## Project Structure

```text
├── README.md
├── transmitter/
│   └── transmitter.ino
└── receiver/
    └── receiver.ino
```

## Setup & Usage

1. Install **ESP32 board support** and a **LoRa library** (such as `LoRa` by Sandeep Mistry) in the Arduino IDE.
2. Open `transmitter/transmitter.ino`, set the matching LoRa frequency for your module/region, and upload it to the **Transmitter ESP32**.
3. Open `receiver/receiver.ino`, set the **same LoRa frequency and sync settings**, and upload it to the **Receiver ESP32**.
4. Power both setups with antennas attached, then press the push button on the transmitter to control the LED on the receiver.

## Notes

- Always connect antennas to LoRa modules before powering them on to avoid RF damage.
- Check local regulations and module hardware specs before selecting the operating frequency.
