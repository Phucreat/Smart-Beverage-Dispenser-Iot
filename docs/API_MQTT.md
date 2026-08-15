# 📡 IoT & MQTT API Specification

This document details the telemetry format, configuration contracts, and MQTT messaging schema used for communication between the **ESP32 Edge Device**, **HiveMQ Cloud Broker**, and **Web POS Dashboard**.

---

## 1. Network & Broker Parameters

| Parameter | Value | Notes |
| :--- | :--- | :--- |
| **Protocol** | MQTT v3.1.1 / v5.0 | Standard IoT Publish/Subscribe |
| **TLS/SSL Encryption** | Enabled | Port 8883 (TCP / MQTTS) & Port 8884 (WSS) |
| **Edge Connection (ESP32)** | `WiFiClientSecure` | Native C++ via `PubSubClient` (Port 8883) |
| **Client Connection (Web)** | `mqtt.js` via WebSockets | Secure WebSocket over SSL `wss://` (Port 8884) |
| **Authentication** | Username / Password | Pre-configured in `config.h` and Web Client |

---

## 2. MQTT Topics & Payload Schemas

### 2.1 Dispensing Telemetry (`drink/report`)
- **Publisher:** ESP32 Microcontroller
- **Subscriber:** Web Dashboard / Cloud Backend
- **Trigger:** Sent immediately upon completion of every successful liquid dispensing cycle.
- **QoS Level:** QoS 0 / QoS 1

#### JSON Payload:
```json
{
  "volume": 250,
  "status": "success",
  "timestamp": 45120
}
```

#### Field Definitions:
| Field | Type | Description |
| :--- | :---: | :--- |
| `volume` | Integer | Actual target volume dispensed in milliliters (ml). |
| `status` | String | Transaction status (`"success"` or `"aborted"`). |
| `timestamp` | Unsigned Long | System uptime in milliseconds (`millis()`). |

---

### 2.2 Remote Configuration (`drink/config`)
- **Publisher:** Web Dashboard (Shop Owner / Manager)
- **Subscriber:** ESP32 Microcontroller
- **Trigger:** Published when the user modifies size presets (S/M/L) in the web settings panel.
- **QoS Level:** QoS 1

#### JSON Payload:
```json
{
  "S": 180,
  "M": 300,
  "L": 550
}
```

#### Field Definitions:
| Field | Type | Description |
| :--- | :---: | :--- |
| `S` | Integer (Optional) | Custom volume in ml for Size Small preset. |
| `M` | Integer (Optional) | Custom volume in ml for Size Medium preset. |
| `L` | Integer (Optional) | Custom volume in ml for Size Large preset. |

---

## 3. Communication Flow Diagram

```mermaid
sequenceDiagram
    autonumber
    actor User as Machine Operator
    participant Keypad as 4x4 Keypad / Sensor
    participant ESP32 as ESP32 Firmware
    participant HiveMQ as HiveMQ Cloud Broker
    participant Web as Web Dashboard (Client)

    Note over ESP32,HiveMQ: Boot Sequence & MQTT Subscription
    ESP32->>HiveMQ: CONNECT (TLS 8883)
    HiveMQ-->>ESP32: CONNACK
    ESP32->>HiveMQ: SUBSCRIBE "drink/config"

    Note over Web,HiveMQ: Web Dashboard Connection
    Web->>HiveMQ: CONNECT (WSS 8884)
    HiveMQ-->>Web: CONNACK
    Web->>HiveMQ: SUBSCRIBE "drink/report"

    Note over User,Web: Remote Configuration Change
    Web->>HiveMQ: PUBLISH "drink/config" {"S":180,"M":300,"L":550}
    HiveMQ->>ESP32: DELIVER "drink/config"
    ESP32->>ESP32: Update RAM Preset Parameters

    Note over User,ESP32: Dispensing Execution
    User->>Keypad: Press 'A' -> Size 'M' (300ml) -> '#'
    ESP32->>ESP32: Closed-Loop PID Dispensing Control
    ESP32->>ESP32: Active Reverse Dynamic Braking
    ESP32->>HiveMQ: PUBLISH "drink/report" {"volume":300,"status":"success"}
    HiveMQ->>Web: DELIVER "drink/report"
    Web->>Web: Update Revenue, Live Feeds, & Chart.js Analytics
```
