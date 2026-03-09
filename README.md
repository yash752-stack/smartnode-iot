# ⚡ SmartNode v1.0 — ESP32 Industrial IoT Monitor

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white"/>
  <img src="https://img.shields.io/badge/OS-FreeRTOS-brightgreen?style=for-the-badge"/>
  <img src="https://img.shields.io/badge/Protocol-MQTT%20TLS-0088cc?style=for-the-badge"/>
  <img src="https://img.shields.io/badge/Intelligence-Z--Score%20%7C%20Adaptive-blueviolet?style=for-the-badge"/>
  <img src="https://img.shields.io/badge/License-MIT-green?style=for-the-badge"/>
</p>

<p align="center">
<b>A production-grade IoT monitoring system — FreeRTOS multi-core architecture, on-device anomaly detection, MQTT telemetry, OTA updates, Telegram alerts, and a live web dashboard. All on a $4 microcontroller.</b>
</p>

---

## What Is This?

SmartNode is not a hello world IoT project. It is a full-stack embedded system that mirrors how real industrial monitoring nodes work — from the sensor ISR all the way to a cloud dashboard.

Every layer is built from first principles:
- FreeRTOS — 6 concurrent tasks pinned across both ESP32 cores
- On-device ML — Z-score anomaly detection plus adaptive threshold learning
- MQTT over TLS — QoS 1 delivery to HiveMQ Cloud with Last Will Testament
- Dual dashboards — built-in ESP32 web server (no internet) plus Node-RED cloud UI
- Telegram bot — instant alerts with /status and /reset commands
- OTA updates — reflash firmware over WiFi without physical access
- SD card logging — persistent CSV data survives reboots
- OLED display — 3-page local UI with live data and network status

---

## System Architecture
```
+==========================================================+
|                  ESP32 Dual Core                         |
+=======================+==================================+
|   Core 1 (App)        |   Core 0 (Protocol)             |
|                       |                                  |
|  Task: Sensor         |  Task: MQTT Manager             |
|  DHT22 every 2s       |  TLS + QoS1 + LWT + Reconnect   |
|  Priority: 5 HIGH     |                                  |
|        |              |  Task: Web Server               |
|     Queue             |  REST API + Live Dashboard      |
|        |              |                                  |
|  Task: Analytics      +-->  Task: Telegram Bot          |
|  Z-score + MA         |  Alerts + /status + /reset      |
|  Heatmap + Adaptive   |                                  |
|        |              |  Hardware Watchdog 30s timeout  |
|  Task: OLED           |  NTP time sync IST UTC+5:30     |
|  3-page flip UI       |  ArduinoOTA over WiFi           |
|                       |                                  |
|  Task: SD Logger      |                                  |
|  CSV append           |                                  |
+==========================================================+
         |                              |
         | WiFi TLS                     | SPI
         v                              v
  +-------------+             +------------------+
  | HiveMQ Cloud|             |  SD Card         |
  | MQTT Broker |             |  smartnode.csv   |
  +------+------+             +------------------+
         |
         v
  +-------------+    +--------------------+
  | Node-RED    |    | Telegram Bot       |
  | Gauges+Chart|    | Instant Alerts     |
  +-------------+    | /status  /reset    |
                     +--------------------+
```

---

## On-Device Intelligence

### Z-Score Anomaly Detection
Every reading is scored against a rolling 20-sample baseline:
```
Z = |value - mean| / stddev

Z > 2.5  ->  WARNING  (statistical outlier)
Z > 3.0  ->  CRITICAL (definite anomaly)
```

### Adaptive Predictive Threshold
Unlike fixed thresholds, SmartNode learns your environment using Welford's online algorithm:
```
After N samples:
  adaptive_high = 0.7 x (mean + 2.5 x stddev) + 0.3 x config_default
  adaptive_low  = 0.7 x (mean - 2.5 x stddev) + 0.3 x config_default
```
The system automatically tightens its alert window as it learns what is normal for your specific environment.

### 24-Hour Heatmap
144 slots at 10-minute resolution accumulate running averages, rendered as a colour-coded grid on the web dashboard.

### Linear Regression Trend
Least-squares slope over the moving window gives trend in degrees C per minute:
```
trend > +0.05 C/min  ->  Rising
trend < -0.05 C/min  ->  Falling
else                 ->  Stable
```

---

## File Structure
```
SmartNode/
|
+-- SmartNode.ino              Main sketch - FreeRTOS tasks, OTA, NTP
+-- src/
|   +-- config.h               ALL credentials and settings in one place
|   +-- Analytics.h/.cpp       Z-score, MA, heatmap, adaptive threshold
|   +-- MQTTManager.h/.cpp     MQTT over TLS, LWT, QoS1, JSON payloads
|   +-- WebDashboard.h/.cpp    ESP32 web server + live HTML/JS dashboard
+-- tools/
|   +-- nodered-flow.json      Import into Node-RED for cloud dashboard
+-- README.md
```

---

## Hardware and Wiring

### Components
| Component | Purpose | Pin |
|---|---|---|
| ESP32 DevKit | Main controller | - |
| DHT22 | Temperature + Humidity | GPIO 4 |
| SSD1306 OLED 128x64 | Local display | SDA=21 SCL=22 |
| MicroSD module | CSV logging | CS=GPIO5 SPI |

### Wiring
```
DHT22
  VCC -> 3.3V   GND -> GND   DATA -> GPIO 4
  10k pull-up between DATA and 3.3V

SSD1306 OLED (I2C)
  VCC -> 3.3V   GND -> GND
  SDA -> GPIO 21   SCL -> GPIO 22

MicroSD (SPI)
  MOSI -> GPIO 23   MISO -> GPIO 19
  SCK  -> GPIO 18   CS   -> GPIO 5
```

---

## Getting Started

### 1. Install Libraries
```
Arduino IDE -> Library Manager -> install:
  DHT sensor library (Adafruit)
  Adafruit Unified Sensor
  PubSubClient
  ArduinoJson
  Adafruit SSD1306
  Adafruit GFX Library
  UniversalTelegramBot
```

### 2. Configure Credentials
Edit src/config.h:
```cpp
#define WIFI_SSID        "your-wifi"
#define WIFI_PASSWORD    "your-password"
#define MQTT_HOST        "your-cluster.s1.eu.hivemq.cloud"
#define MQTT_USER        "your-mqtt-user"
#define MQTT_PASS        "your-mqtt-pass"
#define TELEGRAM_TOKEN   "your-bot-token"
#define TELEGRAM_CHAT_ID "your-chat-id"
```

### 3. HiveMQ Cloud Setup (FREE)
1. Sign up at console.hivemq.cloud
2. Create a free cluster
3. Create credentials and copy to config.h

### 4. Telegram Bot Setup
1. Message @BotFather -> /newbot
2. Copy token to config.h
3. Message @userinfobot -> copy chat ID to config.h

### 5. Flash and Run
```bash
git clone https://github.com/yash752-stack/smartnode-iot.git
# Open SmartNode.ino in Arduino IDE
# Tools -> Board -> ESP32 Dev Module
# Upload
```

### 6. Node-RED Dashboard
1. Install Node-RED + node-red-dashboard
2. Import tools/nodered-flow.json
3. Update MQTT broker credentials
4. Deploy -> open http://localhost:1880/ui

---

## MQTT Telemetry Payload
```json
{
  "device": "smartnode-01",
  "location": "Lab-B204",
  "fw": "1.0.0",
  "ts": 1741500000,
  "uptime": 3600,
  "sensor": {
    "temp": 24.30,
    "hum": 58.10,
    "hi": 24.80
  },
  "analytics": {
    "tempMA": 24.15,
    "humMA": 57.90,
    "tempTrend": 0.012,
    "tempZ": 0.42,
    "humZ": 0.18,
    "anomaly": 0,
    "tHigh": 35.0,
    "tLow": 12.5
  }
}
```

---

## Telegram Bot Commands

| Command | Response |
|---|---|
| /status | Live temp, humidity, heat index, RSSI, uptime |
| /reset | Graceful reboot |
| Automatic | Alert sent on anomaly with 60s cooldown |

---

## Engineering Concepts Demonstrated

| Concept | Implementation |
|---|---|
| FreeRTOS multi-tasking | 6 tasks, 2 cores, priority scheduling |
| Inter-task communication | FreeRTOS queues + mutexes |
| Statistical anomaly detection | Z-score with rolling 20-sample baseline |
| Adaptive ML threshold | Welford online algorithm, blended with config defaults |
| Linear regression trend | Least-squares slope over circular buffer |
| MQTT protocol | QoS 1, TLS 1.2, LWT, retained messages |
| REST API design | 5 endpoints, JSON responses, CORS headers |
| OTA firmware update | ArduinoOTA over WiFi |
| Hardware watchdog | esp_task_wdt resets on task starvation |
| NTP time sync | UTC+5:30 IST, used for CSV timestamps |
| I2C + SPI concurrency | Mutex-protected shared bus access |

---

## Performance

| Metric | Value |
|---|---|
| Sensor task period | 2000 ms |
| Analytics compute time | less than 5 ms |
| MQTT publish latency | less than 200 ms |
| Web dashboard refresh | 2 seconds |
| OTA update support | Over WiFi |
| Hardware watchdog | 30s timeout |
| Free heap at runtime | ~180 KB |

---

## Resume Bullet Points
```
Designed SmartNode, a production-grade ESP32 IoT monitoring system using
FreeRTOS with 6 concurrent tasks across dual cores, implementing on-device
Z-score anomaly detection, adaptive threshold learning via Welford algorithm,
and 24-hour heatmap buffering.

Implemented full IoT stack: MQTT over TLS QoS1 to HiveMQ Cloud, built-in
REST API web dashboard, Telegram bot alerts, SD card CSV logging, OTA
firmware updates, and 3-page OLED local display running concurrently with
hardware watchdog supervision on ESP32.
```

---

## Roadmap

- [ ] Multi-sensor support: MQ-135 air quality, BMP280 pressure
- [ ] Edge ML with TensorFlow Lite Micro anomaly classifier
- [ ] LoRa mesh network for multi-node deployment
- [ ] AWS IoT Core integration
- [ ] Battery and solar power management with deep sleep

---

## Author

**Yash Chaudhary**
B.Tech Electronics and Communication Engineering
The LNM Institute of Information Technology, Jaipur

[![GitHub](https://img.shields.io/badge/GitHub-yash752--stack-181717?style=flat&logo=github)](https://github.com/yash752-stack)

---

## License

MIT License — free to use, modify, and build upon.

---

<p align="center"><i>"Not just a sensor node. A system."</i></p>
