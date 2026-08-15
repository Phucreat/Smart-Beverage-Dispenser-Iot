# 🏗️ System & Firmware Architecture

This document outlines the technical architecture, control theory, and firmware state machine of the **Smart Liquid & Beverage Dispensing IoT System**.

---

## 1. System High-Level Architecture

The system consists of three primary layers:
1. **Physical & Actuation Layer:** Fluid reservoir, 12V DC diaphragm pump, L298N dual H-bridge motor driver, Hall-effect turbine flow sensor (YF-S201), Ultrasonic cup detector (HC-SR04), and HX711 24-bit ADC loadcell platform.
2. **Embedded Control Layer:** ESP32 Dual-Core microcontroller executing FreeRTOS, non-blocking PID control loop, sensor hardware interrupts, LCD display, and 4x4 keypad state machine.
3. **IoT & Cloud Analytics Layer:** HiveMQ Cloud Broker (TLS/WSS), JSON bi-directional payload exchange, and responsive Web Single Page Application (SPA) with Chart.js analytics.

```mermaid
graph TD
    A[4x4 Keypad Input] -->|User Command| ESP32[ESP32 Controller]
    B[HC-SR04 Ultrasonic] -->|Cup Presence| ESP32
    C[HX711 Loadcell] -->|Cup Weight & Size| ESP32
    D[YF-S201 Flow Sensor] -->|Hardware Interrupt Pulses| ESP32
    
    ESP32 -->|PID PWM + Direction| E[L298N Motor Driver]
    E -->|12V DC| F[Diaphragm Fluid Pump]
    ESP32 -->|I2C| G[1602 LCD Display]
    ESP32 -->|GPIO Active LOW| H[Buzzer Alarm]
    
    ESP32 <-->|MQTT over TLS 8883| Broker[HiveMQ Cloud Broker]
    Broker <-->|MQTT over WSS 8884| Web[Web POS & Telemetry Dashboard]
```

---

## 2. Closed-Loop PID Flow Regulation

Dispensing accuracy in low-cost fluid systems is prone to nonlinearities caused by pump motor friction, fluid viscosity variations, and tubing inertia. To achieve precise milliliter dispensing without overshooting, a digital **PID (Proportional - Integral - Derivative)** algorithm is employed.

### 2.1 PID Mathematical Formulation

The discrete PID output is calculated at continuous time steps $\Delta t$:

$$e(t) = V_{\text{target}} - V_{\text{current}}(t)$$

$$u(t) = K_p e(t) + K_i \int_{0}^{t} e(\tau) d\tau + K_d \frac{de(t)}{dt}$$

Where:
- $V_{\text{target}}$: Setpoint dispensing volume (ml).
- $V_{\text{current}}(t)$: Cumulative volume measured via pulse count ($V = \frac{\text{pulses}}{\text{flow\_factor}} \times 1000$).
- $K_p = 3.0403$: Proportional gain for rapid initial response.
- $K_i = 0.7601$: Integral gain to eliminate steady-state error.
- $K_d = 0.4560$: Derivative gain to dampen deceleration before target volume is reached.

### 2.2 Integral Anti-Windup Clamping
To prevent actuator saturation and severe overshoot when $e(t)$ is initially large, the integral accumulator is clamped:
$$\text{integral} = \text{clamp}(\text{integral}, -200, +200)$$

### 2.3 Motor Deadband Compensation
Small DC diaphragm pumps possess static friction that prevents rotation at low PWM values. To guarantee smooth motor operation and avoid stalling:
$$\text{PWM}_{\text{output}} = \begin{cases} 
0, & \text{if } u(t) \le 0 \\
\max(175, \min(255, u(t))), & \text{if } u(t) > 0 
\end{cases}$$

---

## 3. Active Dynamic Reverse Braking

When the target volume is reached, cutting power to a DC motor still results in mechanical inertia spinning the rotor, causing fluid over-dispensing (post-drip).

To instantly stop fluid flow:
1. Cut forward driving signals (`IN1 = LOW, IN2 = LOW`).
2. Apply an **active reverse voltage pulse** (`IN1 = LOW, IN2 = HIGH, PWM = 200`) for **300 ms**.
3. Fully disengage the H-bridge (`IN1 = LOW, IN2 = LOW, PWM = 0`).

This counter-electromotive force (counter-EMF) braking eliminates post-drip volume errors.

---

## 4. Finite State Machine (FSM)

The firmware operates on an event-driven Finite State Machine:

```mermaid
stateDiagram-v2
    [*] --> SYS_IDLE
    
    SYS_IDLE --> SYS_MODE_A : Key 'A' (Size Preset)
    SYS_IDLE --> SYS_MODE_B : Key 'B' (Manual Volume)
    SYS_IDLE --> AutoDetect : Key 'C' (Auto Weight)
    SYS_IDLE --> CleaningMode : Key 'D' (CIP Flush)

    SYS_MODE_A --> SYS_INPUT_QTY : Select S (150ml) / M (250ml) / L (500ml)
    SYS_MODE_B --> SYS_INPUT_QTY : Enter Volume in ml + '#'
    
    SYS_INPUT_QTY --> SYS_WAIT_NEXT_CUP : Enter Batch Count + '#'
    SYS_WAIT_NEXT_CUP --> SYS_FILLING : Cup Detected + '#'
    
    SYS_FILLING --> SYS_WAIT_NEXT_CUP : Cup Completed (currentCup < totalCups)
    SYS_FILLING --> SYS_IDLE : Batch Complete (currentCup == totalCups)
    
    CleaningMode --> SYS_IDLE : Key '*' or Dry-run timeout
    AutoDetect --> SYS_FILLING : Valid Weight Detected
```

---

## 5. Safety & Exception Handling

1. **Ultrasonic Pre-Check (`checkCup`):** Prevents pump actuation if no cup is within $1\text{ cm} \le d \le 15\text{ cm}$.
2. **Dry-Run / No-Water Protection:** During cleaning or dispensing, if the motor runs for $> 10\text{ seconds}$ without generating Flow Sensor interrupt pulses, the motor is automatically killed and an audible triple-beep alert is triggered to protect the diaphragm pump from overheating.
