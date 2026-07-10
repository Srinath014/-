# 📚 Required Libraries

This project requires the following Arduino libraries.

All libraries can be installed directly from the **Arduino IDE Library Manager**.

---

# Arduino IDE Version

Recommended:

- Arduino IDE 2.3.x or later

Board Package:

- ESP32 by Espressif Systems (Latest Stable Version)

---

# Required Libraries

| Library | Author | Version |
|----------|--------|---------|
| TFT_eSPI | Bodmer | Latest |
| Adafruit ADXL345 | Adafruit | Latest |
| Adafruit Unified Sensor | Adafruit | Latest |
| OneWire | Jim Studt, Tom Pollard, Robin James, Paul Stoffregen | Latest |
| DallasTemperature | Miles Burton | Latest |
| ArduinoJson | Benoit Blanchon | Version 6.x or Latest |
| WiFi | ESP32 Core | Built-in |
| HTTPClient | ESP32 Core | Built-in |
| WiFiClientSecure | ESP32 Core | Built-in |
| SPI | Arduino Core | Built-in |
| Wire | Arduino Core | Built-in |

---

# Install Libraries

Open

Arduino IDE

↓

Sketch

↓

Include Library

↓

Manage Libraries

Search and install the following:

## 1. TFT_eSPI

Author:

Bodmer

---

## 2. Adafruit ADXL345

Author:

Adafruit

Install:

- Adafruit ADXL345
- Adafruit Unified Sensor

---

## 3. OneWire

Author:

Jim Studt, Tom Pollard, Robin James, Paul Stoffregen

---

## 4. DallasTemperature

Author:

Miles Burton

---

## 5. ArduinoJson

Author:

Benoit Blanchon

Recommended Version:

6.x or later

---

# ESP32 Board Package

Install the ESP32 board package from:

Boards Manager

Search:

ESP32

Author:

Espressif Systems

Recommended:

Latest Stable Release

---

# TFT_eSPI Configuration

After installing **TFT_eSPI**, edit the `User_Setup.h` file according to your display configuration.

Example location:

### Windows

```
Documents/
└── Arduino/
    └── libraries/
        └── TFT_eSPI/
            └── User_Setup.h
```

Configure:

- ILI9488 Driver
- 480 × 320 Resolution
- ESP32 SPI Pins
- Font Support

---

# Project Dependencies

The project uses:

- ESP32 WiFi
- HTTPS REST API
- ThingsBoard Cloud
- SPI Communication
- I2C Communication
- OneWire Communication
- Analog ADC Reading
- TFT Graphics
- JSON Serialization

---

# Sensor Communication Protocols

| Sensor | Protocol |
|----------|----------|
| ADXL345 Accelerometer | I2C |
| DS18B20 Temperature Sensor | OneWire |
| ACS712 Current Sensor | Analog ADC |
| ILI9488 TFT Display | SPI |
| Active Buzzer | Digital GPIO |

---

# Tested Hardware

- ESP32 DevKit V1 (38 Pin)
- 3.5" ILI9488 SPI TFT Display
- ADXL345 Accelerometer
- DS18B20 Waterproof Temperature Sensor
- ACS712 5A Current Sensor
- Active Buzzer
- ThingsBoard Cloud

---

# Notes

- Ensure all required libraries are installed before compiling.
- Verify the TFT display configuration in `User_Setup.h`.
- Install the latest ESP32 board package from Espressif Systems.
- Upload the sketch after selecting the correct ESP32 board and COM port.
- Internet access is required for uploading telemetry to ThingsBoard Cloud.

---

# Project Developed By

**Srinath**

B.Tech Electronics & Instrumentation Engineering

VNR Vignana Jyothi Institute of Engineering & Technology