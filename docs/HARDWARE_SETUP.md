# 🔌 Hardware Setup & Pinout Specification

Comprehensive wiring guide, pin mapping table, Bill of Materials (BOM), and sensor calibration procedures for the **Smart Liquid & Beverage Dispensing IoT System**.

---

## 1. Bill of Materials (BOM)

| Component | Specification | Quantity | Purpose |
| :--- | :--- | :---: | :--- |
| **Microcontroller** | ESP32 DevKit V1 (30-pin / 38-pin) | 1 | Master MCU, WiFi, FreeRTOS, PID controller |
| **Liquid Pump** | 12V DC Diaphragm Pump (3-5 L/min) | 1 | Food-grade beverage / fluid suction and dispensing |
| **Motor Driver** | L298N Dual H-Bridge Module | 1 | Bi-directional PWM speed control & dynamic braking |
| **Flow Sensor** | YF-S201 (Hall-effect Turbine) | 1 | Fluid pulse counting (0.3 - 6 L/min) |
| **Ultrasonic Sensor**| HC-SR04 | 1 | Cup presence detection (2cm - 400cm) |
| **Weight Sensor** | 1kg - 5kg Strain Gauge Loadcell | 1 | Cup weight measurement for auto-sizing |
| **ADC Module** | HX711 24-bit Precision ADC | 1 | Loadcell signal amplification & digitization |
| **Display** | LCD 1602 with I2C Backpack (PCF8574)| 1 | Real-time user interface & status readout |
| **Keypad** | 4x4 Matrix Membrane Keypad | 1 | Mode selection, volume input, batch control |
| **Alert Buzzer** | 5V Active Buzzer Module | 1 | Audio feedback and error alarms |
| **Power Supply** | 12V 3A - 5A DC Switching Adapter | 1 | Main system power |
| **Step-Down Regulator**| LM2596 / MP1584 Buck Converter | 1 | 12V DC to 5V DC conversion for MCU & sensors |

---

## 2. ESP32 Pin Mapping Table

| ESP32 GPIO | Module Pin | Direction | Function / Description |
| :---: | :---: | :---: | :--- |
| **GPIO 4** | Flow Sensor `OUT` | Input (Pull-up) | Hardware Interrupt (`FALLING`) for turbine pulse detection |
| **GPIO 5** | HC-SR04 `TRIG` | Output | Ultrasonic trigger pulse generator |
| **GPIO 18** | HC-SR04 `ECHO` | Input | Ultrasonic echo pulse return measurement |
| **GPIO 23** | HX711 `DT` (Data) | Input | Serial data bitstream from loadcell ADC |
| **GPIO 19** | HX711 `SCK` (Clock) | Output | Serial clock signal for HX711 |
| **GPIO 2** | L298N `ENA` | Output (PWM) | 5 kHz 8-bit LEDC PWM motor speed control |
| **GPIO 16** | L298N `IN1` | Output | Motor forward / backward direction control |
| **GPIO 17** | L298N `IN2` | Output | Motor forward / backward direction control |
| **GPIO 15** | Buzzer `SIG` | Output | Audio alarm (Active LOW logic in firmware) |
| **GPIO 21** | LCD 1602 `SDA` | I2C Data | Default I2C Data Line (Wire library) |
| **GPIO 22** | LCD 1602 `SCL` | I2C Clock | Default I2C Clock Line (Wire library) |
| **GPIO 13** | Keypad Row 1 | Input / Output | 4x4 Keypad Row Scan |
| **GPIO 12** | Keypad Row 2 | Input / Output | 4x4 Keypad Row Scan |
| **GPIO 14** | Keypad Row 3 | Input / Output | 4x4 Keypad Row Scan |
| **GPIO 27** | Keypad Row 4 | Input / Output | 4x4 Keypad Row Scan |
| **GPIO 26** | Keypad Col 1 | Input / Output | 4x4 Keypad Column Scan |
| **GPIO 25** | Keypad Col 2 | Input / Output | 4x4 Keypad Column Scan |
| **GPIO 33** | Keypad Col 3 | Input / Output | 4x4 Keypad Column Scan |
| **GPIO 32** | Keypad Col 4 | Input / Output | 4x4 Keypad Column Scan |

---

## 3. Power Distribution & Noise Isolation

```
[12V 3A Adapter] 
       |
       +---> [L298N Driver 12V VCC] ---> [12V DC Pump]
       |
       +---> [LM2596 Buck Converter (12V to 5V)]
                    |
                    +---> [ESP32 VIN (5V Rail)]
                    +---> [LCD 1602 VCC]
                    +---> [HC-SR04 VCC]
                    +---> [HX711 VCC]
                    +---> [YF-S201 Flow Sensor VCC]
```

> [!IMPORTANT]
> - **Common Ground (GND):** Ensure the 12V power supply ground, LM2596 ground, and ESP32 GND are securely tied together.
> - **Flyback Protection:** The L298N board contains internal clamp diodes; however, for high-inductance pumps, an external Schottky diode (e.g., 1N5819) across the pump terminals is recommended to eliminate inductive back-EMF spikes.
> - **Decoupling Capacitors:** Place a $100\mu\text{F}$ electrolytic capacitor + $0.1\mu\text{F}$ ceramic capacitor close to the 5V rail feeding the ESP32 and HX711 to suppress voltage ripples caused by motor starts.

---

## 4. Calibration Procedures

### 4.1 Flow Sensor Calibration (`DEFAULT_FLOW_FACTOR`)
1. Dispense a known volume of water (e.g., $500\text{ ml}$) into a graduated measuring cylinder.
2. Read the total pulse count from Serial Monitor ($N_{\text{pulses}}$).
3. Compute the calibrated factor:
   $$\text{flow\_factor} = \frac{N_{\text{pulses}}}{V_{\text{actual\_liters}}}$$
4. Update `DEFAULT_FLOW_FACTOR` in `config.h` (typically $\approx 4980\text{ pulses/liter}$ for food-grade flexible silicone tubing).

### 4.2 Loadcell Calibration (`DEFAULT_LOADCELL_CALIB`)
1. Run `scale.tare()` with no cup on the weighing platform.
2. Place a precision calibration weight (e.g., $100.0\text{ g}$).
3. Calculate:
   $$\text{calibration\_factor} = \frac{\text{raw\_reading}}{\text{known\_weight\_in\_grams}}$$
4. Update `DEFAULT_LOADCELL_CALIB` in `config.h` (calibrated value $\approx 1107.87$).
