# Firmware

| Folder | Board | Role |
|---|---|---|
| [`arduino-mega-controller/`](arduino-mega-controller) | Arduino Mega 2560 | Master controller: sensors, relays, RFID dispensing, LCD, cleaning alarm, UART telemetry |
| [`esp32-firebase-bridge/`](esp32-firebase-bridge) | ESP32 (30-pin DevKit) | Receives UART packets from the Mega and writes them to Firebase Realtime Database |
| [`legacy-fyp2-esp32-blynk/`](legacy-fyp2-esp32-blynk) | ESP32 | Earlier FYP-II prototype: single ESP32 with Blynk dashboard (kept for reference) |

## Libraries (Arduino Library Manager)

- **Mega:** `OneWire`, `DallasTemperature`, `MFRC522`, `LiquidCrystal_I2C` (a version with `lcd.begin()` and no arguments, e.g. *Frank de Brabander* / *johnrickman*)
- **ESP32 bridge:** `Firebase Arduino Client Library for ESP8266 and ESP32` (`Firebase_ESP_Client.h`, by Mobizt)
- **Legacy:** `Blynk`, `OneWire`, `DallasTemperature`, `LiquidCrystal_I2C`

## Mega pin map

| Signal | Pin | | Signal | Pin |
|---|---|---|---|---|
| TDS sensor | A0 | | Dirty-water pump relay | D23 |
| Turbidity sensor | A1 | | Heater relay | D25 |
| Clean-tank level | A2 | | Peltier relay | D27 |
| Processing-tank level | A3 | | Clean-water pump | D29 |
| Dirty-tank level | A4 | | Buzzer | D31 |
| pH sensor | A5 | | Reset button (INPUT_PULLUP) | D30 |
| DS18B20 1-Wire bus | D2 | | RFID SS / RST | D53 / D3 |
| LCD 20×4 I²C (0x27) | SDA 20 / SCL 21 | | RFID SPI | 50 MISO, 51 MOSI, 52 SCK |
| ESP32 link | TX2 16 / RX2 17 | | | |

> The EasyEDA schematic in `docs/images/diagrams/schematic.png` is an earlier wiring revision (float switches on digital pins, relays on D33–D36). **The firmware pin map above is the one used in the final code.**

## UART packet (Mega → ESP32)

115200 baud, one line every 2 s:

```
<dirtyLevel,procLevel,cleanLevel,peltierHotC,peltierColdC,procTempC,tdsPpm,turbidityNTU,pH>\r\n
```

The ESP32 writes it to Firebase at `/sensorReadings`:

```json
{
  "0_WaterAlert": "Water Available",
  "1_dirtyWaterLevel": 0, "2_processingWaterLevel": 0, "3_cleanTankLevel": 0,
  "4_peltierHotTemp": 0, "5_peltierColdTemp": 0, "6_processingTemp": 0,
  "7_tdsValue": 0, "8_turbidityNTU": 0, "9_phValue": 0
}
```

The Unity dashboard and `cloud/google-apps-script/firebase_to_sheets.gs` both read this node.

## Credentials

Credentials are never committed. For each ESP32 sketch:

```
cp secrets.example.h secrets.h   # then edit secrets.h
```

`secrets.h` is listed in `.gitignore`.

## Changes from the version printed in the thesis appendix

The thesis-appendix code was cleaned up so that it compiles and the two boards agree on the protocol:

- Fixed an undefined identifier (`CLEAN_WATER_SENSOR_PIN` → `CLEAN_TANK_SENSOR_PIN`).
- `sendSensorData()` previously used ArduinoJson with undefined `readTDS()/readTurbidity()/readPH()` helpers, and its JSON did not match what the ESP32 parses. It now sends the `<...>` packet above, built from the values already computed for the LCD.
- Matched the UART baud rate on both boards (115200) and made the ESP32 parser accept `\r\n` line endings.
- Read all three DS18B20 sensors (processing, Peltier cold, Peltier hot). The index order is configurable at the top of the sketch.
- LCD set to 20×4 (to match the hardware). RFID UIDs are zero-padded so cards with bytes < 0x10 match. An unknown card now shows "Access Denied".
- Moved Firebase, Wi-Fi and Blynk credentials into `secrets.h`.

These edits have not been re-tested on the original hardware. Check the relay polarity and the sensor indices on your build before running it unattended. The control thresholds and logic are unchanged.
