#ifndef CONFIG_H
#define CONFIG_H

// ==============================================================================
// 1. PIN CONFIGURATION (ESP32 DevKit V1)
// ==============================================================================
#define PIN_FLOW          4     // Hardware Interrupt Pin for Water Flow Sensor (YF-S201)
#define PIN_TRIG          5     // Ultrasonic Sensor Trigger (HC-SR04)
#define PIN_ECHO          18    // Ultrasonic Sensor Echo (HC-SR04)
#define PIN_HX711_DT      23    // Loadcell HX711 Data
#define PIN_HX711_SCK     19    // Loadcell HX711 Clock
#define PIN_ENA           2     // PWM Motor Speed Control (L298N ENA)
#define PIN_IN1           16    // Motor Direction Control IN1
#define PIN_IN2           17    // Motor Direction Control IN2
#define PIN_BUZZER        15    // Active Buzzer (Active LOW in this project design)

// ==============================================================================
// 2. SENSOR CALIBRATION & SYSTEM CONSTANTS
// ==============================================================================
// Flow Sensor pulse factor (Pulses per Liter calibrated with actual fluid viscosity)
#define DEFAULT_FLOW_FACTOR       4980.0f

// HX711 Loadcell scale factor (Raw reading / calibration_factor = grams)
#define DEFAULT_LOADCELL_CALIB    1107.87f

// Default Cup Size Volumes in milliliters (ml)
#define DEFAULT_SIZE_S            150
#define DEFAULT_SIZE_M            250
#define DEFAULT_SIZE_L            500

// Cup Detection distance threshold via Ultrasonic Sensor (cm)
#define CUP_DETECT_MIN_CM         1
#define CUP_DETECT_MAX_CM         15

// Timeout for dry-run/no water detection during cleaning mode (ms)
#define TIMEOUT_NO_WATER_MS       10000

// ==============================================================================
// 3. CLOSED-LOOP PID CONTROLLER PARAMETERS
// ==============================================================================
#define PID_KP                    3.0403
#define PID_KI                    0.7601
#define PID_KD                    0.4560
#define PID_INTEGRAL_MAX          200.0
#define PID_INTEGRAL_MIN         -200.0
#define PWM_MIN_DEADBAND          175     // Overcome pump motor static friction/deadband
#define PWM_MAX_SPEED             255

// ==============================================================================
// 4. NETWORK & MQTT BROKER CONFIGURATION
// ==============================================================================
// Replace with your local WiFi credentials
#define WIFI_SSID                 "YOUR_WIFI_SSID"
#define WIFI_PASSWORD             "YOUR_WIFI_PASSWORD"

// HiveMQ Cloud / Private MQTT Broker (TLS / Secure Port 8883)
#define MQTT_SERVER               "your-cluster.s1.eu.hivemq.cloud"
#define MQTT_PORT                 8883
#define MQTT_USERNAME             "your_mqtt_username"
#define MQTT_PASSWORD             "your_mqtt_password"

// MQTT Topics
#define TOPIC_REPORT              "drink/report"
#define TOPIC_CONFIG              "drink/config"

#endif // CONFIG_H
