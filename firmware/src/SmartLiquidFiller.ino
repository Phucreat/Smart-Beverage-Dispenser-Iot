/**
 * ==============================================================================================
 * Project: Smart Liquid & Beverage Dispensing IoT System
 * Microcontroller: ESP32 Dual-Core (NodeMCU-32S / ESP32 DevKit V1)
 * Framework: Arduino / PlatformIO
 * 
 * Features:
 *  - Real-time Closed-loop PID Flow Rate & Volume Regulation
 *  - Ultrasonic + Loadcell (HX711) Multi-Sensor Cup Detection & Automatic Size Classification
 *  - Active Dynamic Motor Braking to prevent post-drip overshoot
 *  - Bi-directional Cloud Synchronization via Secure MQTT (TLS/SSL) & JSON Payloads
 *  - Comprehensive FSM (Finite State Machine): S/M/L Presets, Custom Input, Auto Sensing, CIP Cleaning
 * ==============================================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <HX711.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Include Configuration Header (Copy config.example.h to config.h for local setup)
#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ================= HARDWARE OBJECTS & INSTANCES =================
LiquidCrystal_I2C lcd(0x27, 16, 2);
HX711 scale;
WiFiClientSecure espClient;
PubSubClient client(espClient);

// ================= KEYPAD CONFIGURATION (4x4 Matrix) =================
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ================= SYSTEM RUNTIME PARAMETERS =================
float calibration_factor = DEFAULT_LOADCELL_CALIB;
float flow_factor        = DEFAULT_FLOW_FACTOR;
int sizeS                = DEFAULT_SIZE_S;
int sizeM                = DEFAULT_SIZE_M;
int sizeL                = DEFAULT_SIZE_L;

volatile long pulseCount = 0;
float flowMilliLitres    = 0.0f;
int targetVolume         = 0;
int totalCups            = 1;
int currentCup           = 1;

// ================= PID CONTROLLER VARIABLES =================
double Kp = PID_KP;
double Ki = PID_KI;
double Kd = PID_KD;
double error = 0, previous_error = 0, integral = 0, derivative = 0;
unsigned long lastTime = 0;

// ================= FINITE STATE MACHINE DEFINITIONS =================
enum SystemState {
  SYS_IDLE,          // Ready state, awaiting mode selection
  SYS_MODE_A,        // Mode A: Fixed Preset Sizes (S/M/L)
  SYS_MODE_B,        // Mode B: Manual Volume Entry (ml)
  SYS_INPUT_QTY,     // Multi-Cup Batch Quantity Input
  SYS_WAIT_NEXT_CUP, // Waiting for cup placement in batch sequence
  SYS_FILLING        // Active Dispensing with PID control
};

SystemState currentState = SYS_IDLE;
SystemState returnState  = SYS_IDLE;
String inputString       = "";

// ================= HARDWARE INTERRUPT (FLOW SENSOR) =================
void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

// ================= MQTT & NETWORK FUNCTIONS =================
void setup_wifi() {
  delay(10);
  lcd.clear();
  lcd.print("Connecting WiFi");
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WiFi Connected!");
    Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
  } else {
    lcd.print("WiFi Offline Mode");
    Serial.println("\nWiFi Connection Failed. Running in Offline Mode.");
  }
  delay(1000);
}

void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  DeserializationError jsonError = deserializeJson(doc, payload, length);
  if (!jsonError) {
    if (doc.containsKey("S")) sizeS = doc["S"];
    if (doc.containsKey("M")) sizeM = doc["M"];
    if (doc.containsKey("L")) sizeL = doc["L"];
    Serial.printf("[MQTT Config Updated] S:%dml, M:%dml, L:%dml\n", sizeS, sizeM, sizeL);
  }
}

void reconnect() {
  if (WiFi.status() != WL_CONNECTED) return;

  static unsigned long lastReconnectAttempt = 0;
  unsigned long now = millis();

  if (!client.connected() && (now - lastReconnectAttempt > 5000)) {
    lastReconnectAttempt = now;
    String clientId = "SmartFiller-";
    clientId += String(random(0xffff), HEX);
    
    Serial.print("Attempting MQTT connection to ");
    Serial.print(MQTT_SERVER);
    Serial.print("...");

    if (client.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD)) {
      Serial.println(" Connected!");
      client.subscribe(TOPIC_CONFIG);
    } else {
      Serial.print(" Failed, rc=");
      Serial.println(client.state());
    }
  }
}

void reportToWeb(int volume) {
  if (client.connected()) {
    StaticJsonDocument<200> doc;
    doc["volume"] = volume;
    doc["status"] = "success";
    doc["timestamp"] = millis();

    char buffer[256];
    serializeJson(doc, buffer);
    client.publish(TOPIC_REPORT, buffer);
    Serial.print("[MQTT Report Sent] ");
    Serial.println(buffer);
  }
}

// ================= CUP DETECTION (ULTRASONIC) =================
bool checkCup() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 30000); // 30ms timeout
  if (duration == 0) return false;

  int distance = duration * 0.034 / 2;
  return (distance >= CUP_DETECT_MIN_CM && distance <= CUP_DETECT_MAX_CM);
}

// ================= UI TRANSITION HELPERS =================
void displayHome() {
  lcd.setCursor(0, 0);
  lcd.print("READY - SELECT  ");
  lcd.setCursor(0, 1);
  lcd.print("A:Size B:Man C:Au");
}

void gotoInputQty(SystemState retState) {
  returnState = retState;
  currentState = SYS_INPUT_QTY;
  inputString = "";
  lcd.clear();
  lcd.print("Target: " + String(targetVolume) + "ml");
  lcd.setCursor(0, 1);
  lcd.print("Qty Cups: ");
}

void promptNextCup() {
  lcd.clear();
  lcd.print("Cup " + String(currentCup) + "/" + String(totalCups) + " " + String(targetVolume) + "ml");
  lcd.setCursor(0, 1);
  lcd.print("Put cup & press#");
}

void returnToMode() {
  if (returnState == SYS_MODE_A) {
    currentState = SYS_MODE_A;
    lcd.clear();
    lcd.print("MODE A: Size");
    lcd.setCursor(0, 1);
    lcd.print("1:S  2:M  3:L");
  } else if (returnState == SYS_MODE_B) {
    currentState = SYS_MODE_B;
    inputString = "";
    lcd.clear();
    lcd.print("MODE B: Manual");
    lcd.setCursor(0, 1);
    lcd.print("Vol(ml):");
  } else {
    currentState = SYS_IDLE;
  }
}

// ================= DISPENSING & MOTOR CONTROL WITH ACTIVE BRAKE =================
void startFilling() {
  if (checkCup()) {
    lcd.clear();
    lcd.print("Filling Cup " + String(currentCup));
    pulseCount = 0;
    flowMilliLitres = 0;

    integral = 0;
    previous_error = targetVolume;
    lastTime = millis();

    currentState = SYS_FILLING;
    digitalWrite(PIN_IN1, HIGH);
    digitalWrite(PIN_IN2, LOW);
  } else {
    lcd.clear();
    lcd.print("NO CUP DETECTED!");
    
    // Buzzer Alert (Active LOW)
    digitalWrite(PIN_BUZZER, LOW);
    delay(500);
    digitalWrite(PIN_BUZZER, HIGH);

    delay(1500);
    promptNextCup();
    currentState = SYS_WAIT_NEXT_CUP;
  }
}

void executeFilling() {
  flowMilliLitres = (pulseCount / flow_factor) * 1000.0f;

  unsigned long now = millis();
  double dt = (now - lastTime) / 1000.0;
  if (dt <= 0) return;
  lastTime = now;

  error = targetVolume - flowMilliLitres;
  integral += error * dt;

  // Anti-Windup Clamping
  if (integral > PID_INTEGRAL_MAX) integral = PID_INTEGRAL_MAX;
  if (integral < PID_INTEGRAL_MIN) integral = PID_INTEGRAL_MIN;

  derivative = (error - previous_error) / dt;
  previous_error = error;

  double output = (Kp * error) + (Ki * integral) + (Kd * derivative);

  int pwm_speed = 0;
  if (error > 0) {
    pwm_speed = (int)output;
    if (pwm_speed > PWM_MAX_SPEED) pwm_speed = PWM_MAX_SPEED;

    // Compensate for motor deadband
    if (pwm_speed < PWM_MIN_DEADBAND && pwm_speed > 0) {
      pwm_speed = PWM_MIN_DEADBAND;
    }
  } else {
    pwm_speed = 0;
  }

  ledcWrite(PIN_ENA, pwm_speed);

  lcd.setCursor(0, 1);
  lcd.print("Fill: " + String((int)flowMilliLitres) + "ml   ");

  if (flowMilliLitres >= targetVolume) {
    stopFilling();
  }
}

void stopFilling() {
  // 1. Cut forward driving signal
  digitalWrite(PIN_IN1, LOW);
  digitalWrite(PIN_IN2, LOW);

  // 2. Active Dynamic Reverse Braking Pulse (300ms) to cancel fluid inertia
  digitalWrite(PIN_IN1, LOW);
  digitalWrite(PIN_IN2, HIGH);
  ledcWrite(PIN_ENA, 200);
  delay(300);

  // 3. Fully stop motor
  digitalWrite(PIN_IN2, LOW);
  ledcWrite(PIN_ENA, 0);

  lcd.clear();
  lcd.print("ENJOY YOUR DRINK");

  // Beep notification
  digitalWrite(PIN_BUZZER, LOW);
  delay(200);
  digitalWrite(PIN_BUZZER, HIGH);

  reportToWeb(targetVolume);
  delay(2000);

  currentCup++;
  if (currentCup > totalCups) {
    lcd.clear();
    lcd.print("BATCH COMPLETE!");
    delay(1500);
    returnToMode();
  } else {
    promptNextCup();
    currentState = SYS_WAIT_NEXT_CUP;
  }
}

// ================= MODE C: AUTO DETECTION VIA LOADCELL & ULTRASONIC =================
void autoDetectMode() {
  lcd.clear();
  lcd.print("PUT CUP ON SCALE");
  delay(2000);

  if (checkCup()) {
    float weight = scale.get_units(10);
    lcd.clear();
    lcd.print("Weight: " + String((int)weight) + "g");
    delay(1000);

    if (weight > 5 && weight <= 20) {
      targetVolume = sizeS;
    } else if (weight > 20 && weight <= 40) {
      targetVolume = sizeM;
    } else if (weight > 40) {
      targetVolume = sizeL;
    } else {
      lcd.setCursor(0, 1);
      lcd.print("Invalid Cup!");
      delay(2000);
      currentState = SYS_IDLE;
      return;
    }

    totalCups = 1;
    currentCup = 1;
    returnState = SYS_IDLE;
    startFilling();
  } else {
    lcd.clear();
    lcd.print("NO CUP DETECTED!");
    delay(2000);
    currentState = SYS_IDLE;
  }
}

// ================= MODE D: CIP CLEANING & NO-WATER PROTECTION =================
void cleaningMode() {
  lcd.clear();
  lcd.print("CLEANING MODE...");
  lcd.setCursor(0, 1);
  lcd.print("Press * to Stop");

  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);
  ledcWrite(PIN_ENA, 255);

  unsigned long lastPulseTime = millis();
  long lastPulseCount = pulseCount;

  while (true) {
    char key = keypad.getKey();
    if (key == '*') break;

    if (pulseCount != lastPulseCount) {
      lastPulseCount = pulseCount;
      lastPulseTime = millis();
    }

    // Safety dry-run protection: If pump runs but no pulses detected
    if (millis() - lastPulseTime > TIMEOUT_NO_WATER_MS) {
      digitalWrite(PIN_IN1, LOW);
      ledcWrite(PIN_ENA, 0);

      lcd.clear();
      lcd.print("ERROR: NO WATER!");
      lcd.setCursor(0, 1);
      lcd.print("Check Tank/Pump");

      for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_BUZZER, LOW);
        delay(300);
        digitalWrite(PIN_BUZZER, HIGH);
        delay(300);
      }
      delay(2000);
      break;
    }
  }

  digitalWrite(PIN_IN1, LOW);
  ledcWrite(PIN_ENA, 0);
  lcd.clear();
  currentState = SYS_IDLE;
}

// ================= SETUP INITIALIZATION =================
void setup() {
  Serial.begin(115200);

  // Motor Driver GPIOs
  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  ledcAttach(PIN_ENA, 5000, 8); // 5 kHz PWM, 8-bit resolution

  // Sensors & Actuators
  pinMode(PIN_FLOW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_FLOW), pulseCounter, FALLING);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH); // Inactive State

  // 1. Initialize LCD Display
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Booting..");
  delay(1000);

  // 2. WiFi Setup
  setup_wifi();

  // 3. Initialize Loadcell HX711
  lcd.clear();
  lcd.print("Init Loadcell...");
  Serial.println("Initializing Loadcell HX711...");
  scale.begin(PIN_HX711_DT, PIN_HX711_SCK);
  scale.set_scale(calibration_factor);
  scale.tare();

  // 4. Secure MQTT Configuration
  espClient.setInsecure(); // Insecure mode for TLS root CA bypass on embedded ESP32
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);

  lcd.clear();
}

// ================= MAIN SUPER LOOP =================
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  char key = keypad.getKey();

  switch (currentState) {
    case SYS_IDLE:
      displayHome();
      if (key == 'A') { returnState = SYS_MODE_A; returnToMode(); }
      if (key == 'B') { returnState = SYS_MODE_B; returnToMode(); }
      if (key == 'C') autoDetectMode();
      if (key == 'D') cleaningMode();
      break;

    case SYS_MODE_A:
      if (key == '1') { targetVolume = sizeS; gotoInputQty(SYS_MODE_A); }
      else if (key == '2') { targetVolume = sizeM; gotoInputQty(SYS_MODE_A); }
      else if (key == '3') { targetVolume = sizeL; gotoInputQty(SYS_MODE_A); }
      else if (key == '*') { currentState = SYS_IDLE; lcd.clear(); }
      break;

    case SYS_MODE_B:
      if (key >= '0' && key <= '9') {
        inputString += key;
        lcd.setCursor(8, 1);
        lcd.print(inputString + "   ");
      } else if (key == '*') {
        currentState = SYS_IDLE;
        lcd.clear();
      } else if (key == '#' && inputString.length() > 0) {
        targetVolume = inputString.toInt();
        gotoInputQty(SYS_MODE_B);
      }
      break;

    case SYS_INPUT_QTY:
      if (key >= '0' && key <= '9') {
        inputString += key;
        lcd.setCursor(10, 1);
        lcd.print(inputString + "  ");
      } else if (key == '*') {
        returnToMode();
      } else if (key == '#' && inputString.length() > 0) {
        totalCups = inputString.toInt();
        if (totalCups <= 0) totalCups = 1;
        currentCup = 1;
        currentState = SYS_WAIT_NEXT_CUP;
        promptNextCup();
      }
      break;

    case SYS_WAIT_NEXT_CUP:
      if (key == '#') {
        startFilling();
      } else if (key == '*') {
        returnToMode();
      }
      break;

    case SYS_FILLING:
      executeFilling();
      break;
  }
}
