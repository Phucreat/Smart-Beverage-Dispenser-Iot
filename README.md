# 🥤 Smart Liquid & Beverage Dispensing IoT System

<div align="center">

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Microcontroller](https://img.shields.io/badge/MCU-ESP32%20Dual--Core-red.svg)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20%7C%20PlatformIO-00979D.svg)](https://platformio.org/)
[![Protocol](https://img.shields.io/badge/IoT-MQTT%20%2F%20TLS%20%2F%20WSS-orange.svg)](https://mqtt.org/)
[![Cloud](https://img.shields.io/badge/Cloud-HiveMQ%20Cloud-yellowgreen.svg)](https://www.hivemq.com/)
[![Frontend](https://img.shields.io/badge/Web%20Dashboard-HTML5%20%7C%20CSS3%20%7C%20Chart.js-blue.svg)](https://chartjs.org/)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)

**An Industrial-Grade, High-Precision Smart Liquid Dispensing Solution with Closed-Loop PID Flow Regulation, Multi-Sensor Fusion, Active Dynamic Braking, and Real-Time IoT Cloud Telemetry.**

[Overview](#-overview) •
[Product Showcase & Demo](#-product-showcase--demo) •
[Key Engineering Highlights](#-key-engineering-highlights) •
[System Architecture](#-system-architecture) •
[Circuit & Schematics](#-circuit--schematics) •
[Firmware FSM](#-firmware-finite-state-machine) •
[Web Dashboard](#-web-pos--iot-telemetry-dashboard) •
[Quick Start Guide](#-quick-start-guide) •
[Documentation](#-documentation)

---

</div>

## 📌 Overview

The **Smart Liquid & Beverage Dispensing IoT System** is a complete embedded mechatronics and IoT solution engineered for high-precision volumetric liquid dispensing in commercial beverage shops, automated bars, and laboratory fluid management.

Powered by an **ESP32 Dual-Core microcontroller**, the system combines discrete **PID closed-loop motor control**, **hardware-interrupt flow sensing**, and **active dynamic reverse braking** to achieve exact milliliter accuracy without post-drip overshoot. The machine communicates in real-time with **HiveMQ Cloud Broker** via secure TLS/WSS protocols, synchronizing all dispensing transactions with a modern **Web POS & Analytics Dashboard**.

---

## 🎬 Product Showcase & Demo

<div align="center">
  <table>
    <tr>
      <td align="center" width="50%">
        <img src="docs/images/product_hardware_photo.jpg" alt="Smart Drink Dispenser Hardware Prototype" width="100%"/>
        <br/>
        <b>📸 Real Hardware Prototype Assembly</b>
      </td>
      <td align="center" width="50%">
        <a href="docs/videos/demo_dispensing_150ml.mp4">
          <img src="docs/images/system_prototype.png" alt="Demo Video Preview" width="100%"/>
        </a>
        <br/>
        <b>▶️ <a href="docs/videos/demo_dispensing_150ml.mp4">Watch Dispensing Demo (150ml Cup)</a></b>
      </td>
    </tr>
  </table>
  
  <p><em>Check out the full 150ml dispensing video demonstration: <a href="docs/videos/demo_dispensing_150ml.mp4"><code>docs/videos/demo_dispensing_150ml.mp4</code></a></em></p>
</div>

---

## ⚡ Key Engineering Highlights

- **🎯 Real-Time Closed-Loop PID Flow Control:** Digital PID algorithm ($K_p = 3.0403, K_i = 0.7601, K_d = 0.4560$) with Anti-Windup Clamping and Motor Deadband Compensation for smooth, non-linear fluid ramp-down.
- **🛑 Active Dynamic Reverse Braking:** Counter-EMF 300ms reverse pulse via L298N H-Bridge eliminates fluid inertia and post-drip overfill upon target volume completion.
- **⚖️ Dual-Sensor Fusion & Automatic Cup Detection:**
  - **Ultrasonic HC-SR04:** Distance-based interlock preventing dry dispensing if no cup is placed ($1\text{ cm} \le d \le 15\text{ cm}$).
  - **HX711 24-bit ADC Loadcell:** Weight measurement for automatic cup size classification (Size S, M, L).
- **📡 Bi-directional Secure IoT Telemetry:**
  - **Uplink (`drink/report`):** Real-time volume, status, and transaction timestamps transmitted to HiveMQ Cloud over TLS (Port 8883).
  - **Downlink (`drink/config`):** Live remote update of cup volume presets directly from the Web Dashboard without reflashing firmware.
- **🛡️ Industrial Safety & Clean-in-Place (CIP) Protection:** Integrated cleaning flush mode with automatic **Dry-Run / No-Water Detection** (stops motor and triggers acoustic alarm if flow pulses stall $> 10\text{s}$).
- **💻 Full-Featured Web Management SPA:** Modern dark-mode interface with Role-Based Access Control (Owner, Manager, Staff), automated revenue accounting, Chart.js visual analytics, and simulated demo mode.

---

## 🏛️ System Architecture

```mermaid
graph TD
    subgraph Sensing_and_Input [Peripherals & Sensors]
        KP[4x4 Matrix Keypad]
        US[HC-SR04 Ultrasonic Sensor]
        LC[HX711 24-bit Loadcell]
        FS[YF-S201 Hall Flow Sensor]
    end

    subgraph Controller [ESP32 Embedded Core]
        FSM[Event-Driven Finite State Machine]
        PID[Discrete PID Controller + Anti-Windup]
        ISR[Hardware Interrupt Pulse Counter]
        LCD[1602 I2C Display]
        BUZ[Active Buzzer Alarm]
    end

    subgraph Actuation [Power & Actuation]
        HBR[L298N H-Bridge Motor Driver]
        PUMP[12V DC Diaphragm Liquid Pump]
    end

    subgraph Cloud_and_Web [IoT Cloud & Analytics]
        BROKER[(HiveMQ Cloud Broker - TLS/WSS)]
        DASH[Web POS Dashboard & Analytics]
    end

    KP -->|Key Events| FSM
    US -->|Cup Proximity| FSM
    LC -->|Cup Weight| FSM
    FS -->|Interrupt Pulses| ISR
    ISR -->|Volume Feedback| PID
    PID -->|PWM & Braking Signal| HBR
    HBR -->|12V Current| PUMP
    FSM -->|Status Readout| LCD
    FSM -->|Error Alert| BUZ
    
    FSM <-->|MQTTS Port 8883| BROKER
    BROKER <-->|WSS Port 8884| DASH
```

---

## 📐 Circuit & Schematics

<div align="center">
  <img src="docs/images/circuit_schematic.png" alt="Circuit Schematic" width="85%"/>
  <p><em>Figure 2: Full Electronic Schematic Diagram & Pinout Connections</em></p>
</div>

---

## ⚙️ Firmware Finite State Machine

The firmware is designed with an event-driven **Finite State Machine (FSM)** ensuring robust transitions across operating modes:

```mermaid
stateDiagram-v2
    [*] --> SYS_IDLE : Boot & Self-Test
    
    SYS_IDLE --> SYS_MODE_A : Key 'A' (Size Preset S/M/L)
    SYS_IDLE --> SYS_MODE_B : Key 'B' (Manual Volume ml)
    SYS_IDLE --> AutoDetect : Key 'C' (Weight Auto-Sense)
    SYS_IDLE --> CleaningMode : Key 'D' (CIP Flush)

    SYS_MODE_A --> SYS_INPUT_QTY : Choose Size 1:S / 2:M / 3:L
    SYS_MODE_B --> SYS_INPUT_QTY : Keypad Digits + '#'
    
    SYS_INPUT_QTY --> SYS_WAIT_NEXT_CUP : Enter Batch Count + '#'
    SYS_WAIT_NEXT_CUP --> SYS_FILLING : Cup Present & Press '#'
    
    SYS_FILLING --> SYS_WAIT_NEXT_CUP : Cup Completed (Multi-cup Batch)
    SYS_FILLING --> SYS_IDLE : Batch Done / Report to Cloud
    
    CleaningMode --> SYS_IDLE : Key '*' or Dry-run Timeout
    AutoDetect --> SYS_FILLING : Valid Cup Weight Detected
```

---

## 📊 Web POS & IoT Telemetry Dashboard

The dashboard is built as an ultra-fast, zero-dependency Single Page Application (SPA) communicating directly with HiveMQ Cloud Broker over secure WebSockets.

| Feature | Description |
| :--- | :--- |
| **📈 Live Telemetry** | Real-time transaction feed, instant volume counter, and machine status pill. |
| **💰 Automated Accounting** | Computes gross revenue per cup size (S, M, L) and custom pricing per ml. |
| **📊 Visual Analytics** | Interactive 7-day revenue trends, cup size distribution, and peak hour volume charts. |
| **⚙️ Remote Config** | Modifies machine cup sizes over the air and synchronizes with ESP32 in under 100ms. |
| **🔐 Multi-tier RBAC** | Pre-configured roles: `Chủ cửa hàng` (Admin), `Quản lý` (Manager), `Nhân viên` (Cashier). |

---

## 🚀 Quick Start Guide

### 1. Hardware Assembly
1. Connect ESP32, L298N driver, sensors, and LCD according to the [Hardware Setup Guide](docs/HARDWARE_SETUP.md).
2. Wire the 12V 3A DC power supply to the L298N power terminal and step down to 5V for the ESP32 using the LM2596 buck regulator.

### 2. Firmware Configuration
1. Open the project in **VSCode + PlatformIO** or **Arduino IDE**.
2. Navigate to `firmware/src/`:
   ```bash
   cp config.example.h config.h
   ```
3. Open `config.h` and configure your credentials:
   ```cpp
   #define WIFI_SSID         "Your_WiFi_Name"
   #define WIFI_PASSWORD     "Your_WiFi_Password"
   #define MQTT_SERVER       "your-cluster.s1.eu.hivemq.cloud"
   #define MQTT_PORT         8883
   #define MQTT_USERNAME     "your_username"
   #define MQTT_PASSWORD     "your_password"
   ```
4. Flash firmware to ESP32:
   - **PlatformIO:** Click `PlatformIO: Upload` (or run `pio run --target upload`).
   - **Arduino IDE:** Select board `ESP32 Dev Module`, baud `115200`, and upload `SmartLiquidFiller.ino`.

### 3. Launching Web Dashboard
1. Open `web-dashboard/index.html` in any web browser.
2. Log in using default credentials:
   - **Username:** `admin`
   - **Password:** `Admin@123`
3. Enjoy real-time synchronization with your machine!

---

## 📂 Project Repository Structure

```
Smart-Drink-Dispenser-IoT/
├── .github/
│   ├── workflows/
│   │   └── ci-build.yml           # Automated CI verification workflow
│   └── ISSUE_TEMPLATE/            # Standardized bug and feature templates
├── docs/
│   ├── images/                    # High-resolution schematics and photos
│   │   ├── product_hardware_photo.jpg  # Actual hardware prototype photo
│   │   ├── circuit_schematic.png       # Complete electronic schematic
│   │   └── system_prototype.png        # System CAD/prototype snapshot
│   ├── videos/                    # Operational video demonstrations
│   │   └── demo_dispensing_150ml.mp4   # 150ml dispensing video demo
│   ├── schematics/                # Editable Draw.io diagrams
│   │   ├── system_architecture.drawio
│   │   ├── firmware_architecture.drawio
│   │   ├── control_flowchart.drawio
│   │   ├── functional_block_diagram.drawio
│   │   └── power_distribution.drawio
│   ├── ARCHITECTURE.md            # Deep-dive control theory & PID formulas
│   ├── HARDWARE_SETUP.md          # Bill of Materials & Pinout table
│   └── API_MQTT.md                # MQTT topic contracts & JSON schemas
├── firmware/
│   ├── src/
│   │   ├── SmartLiquidFiller.ino  # Production-ready modular C++ firmware
│   │   ├── config.example.h       # Safe configuration template (gitignored config.h)
│   ├── platformio.ini             # PlatformIO build configuration
├── web-dashboard/
│   ├── index.html                 # Modern IoT Web POS Dashboard
│   └── README.md                  # Web dashboard deployment guide
├── .gitignore                     # Git ignore rules for embedded & web
├── CONTRIBUTING.md                # Open-source contribution guidelines
├── LICENSE                        # MIT Open Source License
└── README.md                      # Main project documentation
```

---

## 📚 Documentation Links

- 📖 [System Architecture & PID Control Theory](docs/ARCHITECTURE.md)
- 🔌 [Hardware Setup, BOM & Pinout Specifications](docs/HARDWARE_SETUP.md)
- 📡 [IoT MQTT Protocol & API Specifications](docs/API_MQTT.md)
- 🌐 [Web Dashboard Hosting & User Guide](web-dashboard/README.md)

---

## 🤝 Contributing

Contributions, feature requests, and bug reports are welcome! Please check the [Contributing Guidelines](CONTRIBUTING.md) and feel free to open a Pull Request.

---

## 📄 License

This project is open-source and licensed under the [MIT License](LICENSE).
