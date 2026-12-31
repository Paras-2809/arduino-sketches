# 06 - ESP32 LoRa Deep-Sleep Battery Node with Dual Wakeup

A low-power remote LoRa telemetry and alert node using **two ESP32 boards** and **Ra-02 (SX1278)** modules. The transmitter puts both the Ra-02 radio (`LoRa.sleep()`) and the ESP32 into **Deep Sleep** between transmissions, waking up either periodically via the **RTC Timer** (`TIMER_WAKE`) or immediately via an **EXT0 hardware interrupt** on `GPIO 13` (`BTN_WAKE`), while preserving the packet counter in `RTC_DATA_ATTR` memory.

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

- **Transmitter Push Button:** `GPIO 13` (RTC GPIO) to `GND` using internal RTC pull-up
- **Receiver LED:** Anode to `GPIO 13` (via 220Ω–330Ω resistor), Cathode to `GND`

## Payload Format

```text
NODE01,<WakeCount>,<COLD_BOOT BTN_WAKE TIMER_WAKE |>
```

## Files

- `transmitter/transmitter.ino` — Wakes on 15s RTC timer or instant `GPIO 13` button press, transmits wakeup cause + persistent RTC counter, waits for button release, and re-enters Deep Sleep.
- `receiver/receiver.ino` — Continuously monitors incoming packets, tracks missed wake counts, logs RSSI/SNR, and toggles the LED on `BTN_WAKE` alerts.
