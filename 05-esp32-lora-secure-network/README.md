# 05 - ESP32 LoRa Addressed Network with SyncWord & Packet Verification

A secure, multi-node-ready LoRa control sketch using **two ESP32 boards** and **Ra-02 (SX1278)** modules. Instead of broadcasting plain-text commands on the default channel, this project adds a custom **SyncWord (`0xF3`)**, **hardware CRC**, **4-byte packet headers (`Destination`, `Sender`, `MessageID`, `Length`)**, and a **rolling keyed signature** to filter out stray interference and unauthorized triggers.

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

## Packet Format

```text
[ Dest (1B) ][ Src (1B) ][ MsgID (1B) ][ Len (1B) ][ "TOGGLE|<4-char Hex Sig>" ]
```

> **Note:** The keyed 16-bit signature demonstrates lightweight packet verification for hobby and learning prototypes. For high-security deployments, use standard cryptographic authentication/encryption (such as AES-128) with persistent anti-replay counters.

## Files

- `transmitter/transmitter.ino` — Node `0x01`; sends signed `TOGGLE` commands to Node `0x02` on button press (plus `'f'` and `'w'` Serial test modes for invalid key and wrong-address testing).
- `receiver/receiver.ino` — Node `0x02`; validates header length, target address, and rolling signature before toggling the LED.
