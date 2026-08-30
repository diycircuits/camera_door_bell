# Camera Door Bell ⚡

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Microcontroller](https://img.shields.io/badge/Platform-ESP32%20%7C%20Arduino-blue.svg)](https://www.arduino.cc/)
[![DIY CIRCUITS](https://img.shields.io/badge/Author-Rahul%20Warade-orange.svg)](https://diycircuits.in)

An industrial-grade Embedded Systems and IoT solution developed for automated monitoring, actuation, and wireless data telemetry.

---

## 🌟 Project Highlights
- 📡 **Wireless Telemetry:** Real-time communication via WiFi, ESP-NOW, MQTT, or LoRa.
- ⚡ **Low Latency Sensing:** High-frequency sampling and responsive closed-loop control.
- 🛡️ **Fail-Safe Design:** Watchdog timer integration and automatic reconnection algorithms.

---

## 🔌 Hardware Circuit & Pinout Configuration
| Component / Sensor | Microcontroller Pin (ESP32/Arduino) | Function Description |
|--------------------|-------------------------------------|----------------------|
| Primary Sensor Input | GPIO 34 / A0 (Analog) | Real-time parameter acquisition |
| Actuator / Relay Output | GPIO 26 / D4 (Digital Output) | Automated switching & motor control |
| Status LED / Buzzer | GPIO 2 / D13 | Visual & audible state indicators |
| Communication Bus | TX2 (GPIO 17) / RX2 (GPIO 16) | Serial telemetry / Peripheral interface |
| Power Supply | VCC (3.3V / 5V), GND | Regulated DC power input |

---

## 🛠️ Software & Tools
- **Development Environment:** Arduino IDE / PlatformIO / VS Code
- **Baud Rate:** `115200` bps
- **Core Libraries:** Arduino Core, WiFi, ESP-NOW, PubSubClient, Wire, Adafruit Sensor drivers

---

## ⚡ Flashing & Deployment

1. Install target board core (ESP32 / Arduino AVR) in Arduino IDE Board Manager.
2. Connect the microcontroller via high-quality USB data cable.
3. Open [`camera_door_bell.ino`](camera_door_bell.ino) in Arduino IDE.
4. Select board model and COM port.
5. Click **Upload**.
6. Open **Serial Monitor** at **115200 baud** to verify sensor initialization.


---

## 👨‍💻 Project Author & Organization

### **Rahul Warade**
*Founder & Electronics Engineer — **DIY CIRCUITS***  
📍 **Location:** Nagpur, Maharashtra, India  
📧 **Email:** [info@diycircuits.in](mailto:info@diycircuits.in)  
📞 **Phone:** [+91 84461 73429](tel:+918446173429)  
🏢 **Address:** 373 Panchpaoli Rd, Balabhaupeth, Nagpur, Maharashtra – 440017, India  

---

### 🏢 **About DIY CIRCUITS**
*Electronics Development, Custom Prototyping & AIoT Solutions*

#### 🎯 **Core Expertise:**
- **Embedded Systems:** Arduino, ESP32, ESP8266, STM32, Raspberry Pi
- **IoT & Automation:** MQTT, HTTP, ESP-NOW, LoRa, GSM/4G LTE, BLE
- **PCB Design & Hardware:** Schematic Capture, Multilayer PCB Layout, Gerber Validation
- **AI & Computer Vision:** Python, OpenCV, YOLO, MediaPipe, Edge AI
- **Rapid Prototyping:** Custom Sensor Integration, Industrial Firmware & Actuators

---

## 📬 Contact & Inquiries
For project inquiries, custom electronics development, commercial licensing, or technical collaboration:
- 🌐 **Email:** [info@diycircuits.in](mailto:info@diycircuits.in)
- 📞 **Direct:** +91 84461 73429

