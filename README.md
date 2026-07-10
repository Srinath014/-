# 🏭 Industrial Machine Health Monitoring & Predictive Maintenance System

An ESP32-based Industrial IoT (IIoT) solution for real-time machine condition monitoring using multiple sensors, a local Human Machine Interface (HMI), and cloud-based visualization through ThingsBoard.

The system continuously monitors machine temperature, vibration, and current consumption, evaluates machine health in real time, displays live data on a TFT display, uploads telemetry to the cloud, and generates alerts when abnormal operating conditions are detected.

---

# 📌 Project Overview

Industrial machines often fail unexpectedly due to increasing vibration, overheating, or abnormal current consumption. This project continuously monitors these parameters and detects abnormal operating conditions before they develop into major faults.

The system consists of:

- ESP32 as the main controller
- Multiple industrial sensors
- 3.5" TFT Human Machine Interface
- WiFi Connectivity
- ThingsBoard Cloud Dashboard
- Audible Alert System
- Machine Health Evaluation Logic

The goal is to provide operators with continuous visibility into machine condition and enable preventive maintenance through continuous monitoring.

---

# 🚀 Features

## Real-Time Monitoring

- Live Temperature Monitoring
- Live Current Monitoring
- Live Vibration Monitoring
- Machine Health Calculation
- Uptime Monitoring
- WiFi Status
- ThingsBoard Connection Status

---

## Industrial HMI

A custom industrial dashboard is displayed directly on the 3.5" TFT Display.

Displays:

- Temperature
- Current
- Vibration
- Machine Status
- WiFi Status
- Cloud Status
- Uptime
- Machine Health %

---

## Machine Health Evaluation

The ESP32 continuously evaluates machine condition using predefined thresholds.

Health States

🟢 Healthy

🟡 Warning

🔴 Critical

The overall machine status is determined by combining:

- Temperature
- Current
- Vibration

The worst detected condition determines the current machine status.

---

## Audible Alerts

An active buzzer provides on-site alerts.

Healthy

- Silent

Warning

- Periodic Beep

Critical

- Continuous Alarm

---

## Cloud Monitoring

Sensor data is transmitted over WiFi to ThingsBoard Cloud.

Live telemetry includes:

- Temperature
- Current
- Vibration
- Machine Status
- WiFi Signal Strength
- Uptime

The dashboard can be accessed remotely through any web browser.

---

## Predictive Maintenance Concept

This project demonstrates the foundation of a predictive maintenance system.

Current implementation:

- Continuous monitoring of machine operating conditions
- Machine health scoring
- Early warning based on predefined thresholds
- Detection of degrading machine conditions before severe failure

Future improvements may include:

- Machine Learning based failure prediction
- Remaining Useful Life (RUL) estimation
- Historical trend analysis
- Automatic anomaly detection
- Predictive maintenance scheduling

---

# 🛠 Hardware Components

| Component | Description |
|------------|-------------|
| ESP32 DevKit V1 | Main Controller |
| 3.5" ILI9488 TFT Display | Human Machine Interface |
| ADXL345 | 3-Axis Accelerometer for Vibration Monitoring |
| DS18B20 | Waterproof Temperature Sensor |
| ACS712 5A | Current Sensor |
| Active Buzzer | Audible Alarm |
| Breadboard | Prototype Connections |
| Jumper Wires | Wiring |
| USB Cable | Power & Programming |

---

# 🔌 Sensor Connections

## ADXL345

| ADXL345 | ESP32 |
|----------|-------|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

---

## DS18B20

| DS18B20 | ESP32 |
|----------|-------|
| VCC | 3.3V |
| DATA | GPIO32 |
| GND | GND |

Note:
A 4.7kΩ pull-up resistor is recommended between DATA and VCC.

---

## ACS712

| ACS712 | ESP32 |
|---------|-------|
| VCC | 5V |
| GND | GND |
| OUT | GPIO34 (ADC) |

---

## Active Buzzer

| Buzzer | ESP32 |
|---------|-------|
| + | GPIO13 |
| - | GND |

---

## TFT Display (ILI9488)

Configured using TFT_eSPI.

SPI Connections:

| TFT | ESP32 |
|-----|-------|
| MOSI | GPIO23 |
| MISO | GPIO19 |
| SCK | GPIO18 |
| CS | GPIO5 |
| DC | GPIO2 |
| RST | GPIO4 |

---

# 📡 Cloud Platform

ThingsBoard Cloud

Data transmitted:

- Temperature
- Current
- Vibration
- Machine Status
- WiFi RSSI
- Uptime

Communication Protocol

HTTPS REST API

---

# 🖥 Dashboard

The ThingsBoard dashboard displays

- Live Temperature
- Live Current
- Live Vibration
- Machine Status
- WiFi Status
- Cloud Status
- Historical Telemetry

---

# ⚙ Software Used

- Arduino IDE
- ThingsBoard Cloud
- ESP32 Arduino Core
- Git
- GitHub

---

# 📚 Arduino Libraries

- TFT_eSPI (Bodmer)
- Adafruit ADXL345
- Adafruit Unified Sensor
- OneWire
- DallasTemperature
- ArduinoJson
- WiFi
- HTTPClient

---

# 📊 Working Principle

1. ESP32 initializes all sensors.
2. Temperature, vibration, and current values are sampled continuously.
3. Sensor readings are processed.
4. Machine health is evaluated.
5. Status is classified as Healthy, Warning, or Critical.
6. Results are displayed on the TFT display.
7. Telemetry is uploaded to ThingsBoard Cloud.
8. Audible alerts are activated if thresholds are exceeded.

---

# 📷 Project Images

Add your project photos here.

Example:

```
images/
│
├── setup.jpg
├── dashboard.jpg
├── thingsboard.jpg
├── wiring.jpg
```

---

# 📂 Project Structure

```
Industrial-Machine-Health-Monitor/

│── src/
│     main.ino
│
│── images/
│
│── User_Setup.h
│
│── README.md
│
│── LICENSE
```

---

# 🎯 Applications

- Industrial Machine Monitoring
- Preventive Maintenance
- Smart Manufacturing
- Industrial IoT (IIoT)
- Factory Automation
- Motor Condition Monitoring
- Educational Embedded Systems Projects

---

# 🔮 Future Scope

- Android Application
- Historical Data Analytics
- AI-based Fault Prediction
- Machine Learning Integration
- Predictive Failure Estimation
- Remaining Useful Life Prediction
- Email & SMS Alerts
- OTA Firmware Updates
- MQTT Communication
- Multi-Machine Monitoring

---

# 👨‍💻 Developed By

**Srinath**

B.Tech Electronics & Instrumentation Engineering

VNR Vignana Jyothi Institute of Engineering & Technology

---

# ⭐ If you found this project useful, consider giving it a Star!