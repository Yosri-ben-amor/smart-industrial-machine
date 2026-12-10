
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <math.h>
#include <string.h>
#include "DHT.h"
#include "secrets.h"

// =====================================
// 1. WIFI CONFIGURATION
// =====================================

const char* ssid = "YOUR_WIFI_NAME";
const char* wifi_password = "PASSWORD WIFI";

// =====================================
// 2. MQTT CONFIGURATION
// =====================================

const char* mqtt_server = "YOUR MQTT_SERVER";
const int mqtt_port = 1883;

const char* mqtt_user = "esp32";
const char* mqtt_password = "YOUR MQTT PASSWORD";

const char* mqtt_topic = "smart-machine/sensors";

WiFiClient espClient;
PubSubClient client(espClient);

// =====================================
// 3. SENSOR PINS
// =====================================

// GY-61 ADXL335
#define X_PIN 35
#define Y_PIN 32
#define Z_PIN 33

// DHT11
#define DHTPIN 27
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// L298N
#define ENA 23
#define IN1 18
#define IN2 19

// ACS712
#define ACS_PIN 34

// Encoder
#define ENCODER_A 25

// =====================================
// 4. NEW COMPONENTS
// =====================================

#define BUTTON_PIN 13
#define RED_LED_PIN 4
#define GREEN_LED_PIN 14
#define BUZZER_PIN 22

// =====================================
// 5. MOTOR PWM CONFIGURATION
// =====================================

const int PWM_FREQ = 1000;
const int PWM_RESOLUTION = 8;

int motorPWM = 80;

bool motorRunning = false;

unsigned long motorStartTime = 0;

const unsigned long STARTUP_GRACE_MS = 3000;

// =====================================
// 6. ALARM THRESHOLDS
// =====================================

const float TEMPERATURE_LIMIT = 27.0;
const float CURRENT_LIMIT = 0.9;
const float RPM_LIMIT = 500.0;

// =====================================
// 7. BUTTON DEBOUNCE
// =====================================

int lastButtonReading = HIGH;
int buttonState = HIGH;

unsigned long lastDebounceTime = 0;

const unsigned long DEBOUNCE_DELAY = 50;

// =====================================
// 8. ACS712 CONFIGURATION
// =====================================

// ACS712 5A = 185 mV/A
// Voltage divider: 1.2k + 1.2k
// Effective sensitivity = 92.5 mV/A

const float ACS_SENSITIVITY = 0.0925;

float zeroVoltage = 0;
float current = 0;

// =====================================
// 9. ENCODER CONFIGURATION
// =====================================

const float PULSES_PER_REVOLUTION = 11.0;

volatile unsigned long pulseCount = 0;

unsigned long previousTime = 0;

float rpm = 0;

// =====================================
// 10. VIBRATION CONFIGURATION
// =====================================

const int SAMPLE_COUNT = 500;
const unsigned long SAMPLE_PERIOD_US = 2000;

const int CALIBRATION_WINDOWS = 10;

const float ALERT_THRESHOLD = 20.0;
const int ALERT_CONFIRMATION = 3;

const float RECOVERY_THRESHOLD = 10.0;
const int RECOVERY_CONFIRMATION = 3;

// =====================================
// 11. GLOBAL VARIABLES
// =====================================

float referenceRMS = 0.0;
float calibrationSum = 0.0;

int calibrationCount = 0;
int highVibrationCount = 0;
int recoveryCount = 0;

bool calibrationComplete = false;
bool alertActive = false;

float currentTemperature = NAN;

bool temperatureAlert = false;
bool systemAlarm = false;

float currentVibrationRMS = 0.0;

// =====================================
// 12. ENCODER INTERRUPT
// =====================================

void IRAM_ATTR encoderISR() {
  pulseCount++;
}

// =====================================
// 13. MOTOR CONTROL
// =====================================

void setMotorSpeed(int speedPWM) {

  speedPWM = constrain(speedPWM, 0, 255);

  if (speedPWM == 0) {

    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    ledcWrite(ENA, 0);

    return;
  }

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  ledcWrite(ENA, speedPWM);
}

// =====================================
// 14. START MOTOR
// =====================================

void startMotor() {

  if (motorRunning) return;

  noInterrupts();
  pulseCount = 0;
  interrupts();

  rpm = 0;

  previousTime = millis();

  motorStartTime = millis();

  // Reset vibration calibration for a new run
  referenceRMS = 0;
  calibrationSum = 0;
  calibrationCount = 0;

  calibrationComplete = false;

  highVibrationCount = 0;
  recoveryCount = 0;

  alertActive = false;

  setMotorSpeed(motorPWM);

  motorRunning = true;

  Serial.println();
  Serial.println("========== MOTOR STARTED ==========");
  Serial.println("PWM: 80 / 255");
  Serial.println("Vibration calibration restarting...");
  Serial.println("===================================");
}

// =====================================
// 15. STOP MOTOR
// =====================================

void stopMotor() {

  if (!motorRunning) return;

  setMotorSpeed(0);

  motorRunning = false;

  noInterrupts();
  pulseCount = 0;
  interrupts();

  rpm = 0;

  alertActive = false;

  highVibrationCount = 0;
  recoveryCount = 0;

  calibrationComplete = false;
  calibrationCount = 0;
  calibrationSum = 0;
  referenceRMS = 0;

  updateAlarmOutputs();

  Serial.println();
  Serial.println("========== MOTOR STOPPED ==========");
  Serial.println("Motor PWM = 0");
  Serial.println("===================================");
}

// =====================================
// 16. BUTTON CONTROL
// =====================================

void handleMotorButton() {

  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {

    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {

    if (reading != buttonState) {

      buttonState = reading;

      // One press = toggle motor
      if (buttonState == LOW) {

        if (motorRunning) {

          stopMotor();

        } else {

          startMotor();
        }
      }
    }
  }

  lastButtonReading = reading;
}

// =====================================
// 17. ALARM OUTPUTS
// =====================================

bool updateAlarmOutputs() {

  // Temperature alarm
  temperatureAlert =
      !isnan(currentTemperature) &&
      currentTemperature > TEMPERATURE_LIMIT;

  // Motor protection checks only after startup grace period
  bool motorReady =
      motorRunning &&
      (millis() - motorStartTime >= STARTUP_GRACE_MS);

  bool rpmAlarm =
      motorReady && rpm < RPM_LIMIT;

  bool currentAlarm =
      motorReady && current > CURRENT_LIMIT;

  // Vibration alarm: activate immediately above 50 g
  bool vibrationAlarm =
      motorRunning && (currentVibrationRMS > 50.0);

  // Any abnormal condition activates buzzer
  systemAlarm =
      temperatureAlert ||
      vibrationAlarm ||
      rpmAlarm ||
      currentAlarm;

  // Red LED: temperature only
  digitalWrite(
    RED_LED_PIN,
    temperatureAlert ? HIGH : LOW
  );

  // Green LED: no abnormal condition
  digitalWrite(
    GREEN_LED_PIN,
    systemAlarm ? LOW : HIGH
  );

  // Buzzer: all abnormal conditions
  digitalWrite(
    BUZZER_PIN,
    systemAlarm ? HIGH : LOW
  );

  return systemAlarm;
}

// =====================================
// 18. READ ACS712 VOLTAGE
// =====================================

float readACSVoltage() {

  uint32_t total = 0;

  for (int i = 0; i < 100; i++) {

    total += analogReadMilliVolts(ACS_PIN);

    delayMicroseconds(500);
  }

  return (total / 100.0) / 1000.0;
}

// =====================================
// 19. CALIBRATE ACS712
// =====================================

float calibrateACS() {

  float total = 0;

  for (int i = 0; i < 100; i++) {

    total += readACSVoltage();

    delay(5);
  }

  return total / 100.0;
}

// =====================================
// 20. UPDATE RPM AND CURRENT
// =====================================

void updateMotorMeasurements() {

  unsigned long currentTime = millis();

  float elapsedSeconds =
      (currentTime - previousTime) / 1000.0;

  previousTime = currentTime;

  // RPM calculation
  noInterrupts();

  unsigned long pulses = pulseCount;

  pulseCount = 0;

  interrupts();

  if (elapsedSeconds > 0) {

    rpm =
        (pulses / PULSES_PER_REVOLUTION)
        * (60.0 / elapsedSeconds);
  }

  // Current measurement
  float measuredVoltage = readACSVoltage();

  current =
      (measuredVoltage - zeroVoltage)
      / ACS_SENSITIVITY;

  current = fabs(current);

  // Serial display
  Serial.println();
  Serial.println("========== MOTOR DATA ==========");

  Serial.print("Motor: ");
  Serial.println(motorRunning ? "RUNNING" : "STOPPED");

  Serial.print("PWM: ");
  Serial.print(
    motorRunning ? (motorPWM * 100.0) / 255.0 : 0,
    1
  );
  Serial.println(" %");

  Serial.print("Encoder Pulses: ");
  Serial.println(pulses);

  Serial.print("RPM: ");
  Serial.print(rpm, 1);
  Serial.println(" tr/min");

  Serial.print("Current: ");
  Serial.print(current, 3);
  Serial.println(" A");

  Serial.print("ACS Voltage: ");
  Serial.print(measuredVoltage, 3);
  Serial.println(" V");

  Serial.println("================================");
}

// =====================================
// 21. WIFI CONNECTION
// =====================================

void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, wifi_password);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

// =====================================
// 22. MQTT CONNECTION
// =====================================

void connectMQTT() {

  while (!client.connected()) {

    Serial.print("Connecting to MQTT...");

    if (client.connect(
          "ESP32_SmartMachine",
          mqtt_user,
          mqtt_password)) {

      Serial.println("MQTT connected!");

    } else {

      Serial.print("Failed, state: ");
      Serial.println(client.state());

      delay(3000);
    }
  }
}

// =====================================
// 23. READ TEMPERATURE
// =====================================

void readTemperature() {

  float temperature = dht.readTemperature();

  if (isnan(temperature)) {

    currentTemperature = NAN;

    Serial.println("DHT11: Reading error!");

  } else {

    currentTemperature = temperature;

    Serial.print("Temperature: ");
    Serial.print(currentTemperature);
    Serial.println(" °C");
  }
}

// =====================================
// 24. CALCULATE VIBRATION RMS
// =====================================

float calculateVibrationRMS() {

  double sumX = 0;
  double sumY = 0;
  double sumZ = 0;

  double sumSquareX = 0;
  double sumSquareY = 0;
  double sumSquareZ = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    // Check button frequently during sampling
    handleMotorButton();

    unsigned long sampleStart = micros();

    int x = analogRead(X_PIN);
    int y = analogRead(Y_PIN);
    int z = analogRead(Z_PIN);

    sumX += x;
    sumY += y;
    sumZ += z;

    sumSquareX += (double)x * x;
    sumSquareY += (double)y * y;
    sumSquareZ += (double)z * z;

    unsigned long elapsed = micros() - sampleStart;

    if (elapsed < SAMPLE_PERIOD_US) {

      delayMicroseconds(SAMPLE_PERIOD_US - elapsed);
    }
  }

  double meanX = sumX / SAMPLE_COUNT;
  double meanY = sumY / SAMPLE_COUNT;
  double meanZ = sumZ / SAMPLE_COUNT;

  double varianceX =
      (sumSquareX / SAMPLE_COUNT) - meanX * meanX;

  double varianceY =
      (sumSquareY / SAMPLE_COUNT) - meanY * meanY;

  double varianceZ =
      (sumSquareZ / SAMPLE_COUNT) - meanZ * meanZ;

  if (varianceX < 0) varianceX = 0;
  if (varianceY < 0) varianceY = 0;
  if (varianceZ < 0) varianceZ = 0;

  return sqrt(varianceX + varianceY + varianceZ);
}

// =====================================
// 25. SEND MQTT DATA
// =====================================

void publishData(
    float currentRMS,
    float variation,
    const char* status,
    bool alertEvent
) {

  char payload[512];
  char temperatureValue[20];

  if (isnan(currentTemperature)) {

    strcpy(temperatureValue, "null");

  } else {

    snprintf(
      temperatureValue,
      sizeof(temperatureValue),
      "%.2f",
      currentTemperature
    );
  }

  snprintf(
    payload,
    sizeof(payload),

    "{"
      "\"temperature\":%s,"
      "\"vibration_rms_counts\":%.2f,"
      "\"reference_rms_counts\":%.2f,"
      "\"variation_percent\":%.2f,"
      "\"alert_active\":\"%s\","
      "\"alert_event\":%s,"
      "\"current\":%.3f,"
      "\"rpm\":%.1f,"
      "\"motor_running\":%s,"
      "\"temperature_alert\":%s,"
      "\"system_alarm\":%s"
    "}",

    temperatureValue,
    currentRMS,
    referenceRMS,
    variation,
    status,
    alertEvent ? "true" : "false",
    current,
    rpm,
    motorRunning ? "true" : "false",
    temperatureAlert ? "true" : "false",
    systemAlarm ? "true" : "false"
  );

  if (client.connected()) {

    bool sent = client.publish(mqtt_topic, payload);

    Serial.print("MQTT publish: ");
    Serial.println(sent ? "SUCCESS" : "FAILED");

    Serial.println("MQTT JSON:");
    Serial.println(payload);
  }
}

// =====================================
// 26. PROCESS VIBRATION
// =====================================

void processVibration() {

  float currentRMS = calculateVibrationRMS();
  currentVibrationRMS = currentRMS;

  Serial.print("Vibration RMS: ");
  Serial.println(currentRMS);

  // Update motor measurements
  updateMotorMeasurements();

  // Update outputs and alarm conditions
  updateAlarmOutputs();

  // If motor is stopped, do not calibrate vibration
  if (!motorRunning) {

    publishData(
      currentRMS,
      0,
      systemAlarm ? "ALERT" : "NORMAL",
      false
    );

    return;
  }

  // Initial vibration calibration
  if (!calibrationComplete) {

    calibrationSum += currentRMS;
    calibrationCount++;

    Serial.print("Calibration: ");
    Serial.print(calibrationCount);
    Serial.print("/");
    Serial.println(CALIBRATION_WINDOWS);

    if (calibrationCount >= CALIBRATION_WINDOWS) {

      referenceRMS =
          calibrationSum / CALIBRATION_WINDOWS;

      calibrationComplete = true;

      Serial.println("Calibration completed!");

      Serial.print("Reference RMS: ");
      Serial.println(referenceRMS);
    }

    updateAlarmOutputs();

    const char* status =
        systemAlarm ? "ALERT" : "CALIBRATING";

    publishData(
      currentRMS,
      0,
      status,
      false
    );

    return;
  }

  // Calibration error
  if (referenceRMS <= 0.01) {

    updateAlarmOutputs();

    publishData(
      currentRMS,
      0,
      systemAlarm ? "ALERT" : "CALIBRATION_ERROR",
      false
    );

    return;
  }

  // Vibration variation
  float variation =
      ((currentRMS - referenceRMS) / referenceRMS) * 100.0;

  bool alertEvent = false;

  // Alert detection
  if (variation > ALERT_THRESHOLD) {

    highVibrationCount++;
    recoveryCount = 0;

    if (!alertActive &&
        highVibrationCount >= ALERT_CONFIRMATION) {

      alertActive = true;
      alertEvent = true;

      Serial.println("!!! VIBRATION ALERT !!!");
    }

  } else {

    highVibrationCount = 0;

    // Recovery
    if (alertActive &&
        variation < RECOVERY_THRESHOLD) {

      recoveryCount++;

      if (recoveryCount >= RECOVERY_CONFIRMATION) {

        alertActive = false;
        recoveryCount = 0;

        Serial.println("Vibration returned to normal.");
      }

    } else if (alertActive) {

      recoveryCount = 0;
    }
  }

  // Update all alarm outputs
  updateAlarmOutputs();

  // General machine status
  const char* status =
      systemAlarm ? "ALERT" : "NORMAL";

  Serial.print("Variation: ");
  Serial.print(variation);
  Serial.println("%");

  Serial.print("Temperature Alert: ");
  Serial.println(temperatureAlert ? "YES" : "NO");

  Serial.print("System Alarm: ");
  Serial.println(systemAlarm ? "ACTIVE" : "NORMAL");

  // Publish all sensor data
  publishData(
    currentRMS,
    variation,
    status,
    alertEvent
  );
}

// =====================================
// 27. SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // ------------------------------
  // MOTOR PINS
  // ------------------------------

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  // ------------------------------
  // ACS712
  // ------------------------------

  pinMode(ACS_PIN, INPUT);

  // ------------------------------
  // ENCODER
  // ------------------------------

  pinMode(ENCODER_A, INPUT);

  // ------------------------------
  // NEW COMPONENTS
  // ------------------------------

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  // ------------------------------
  // ADC CONFIGURATION
  // ------------------------------

  analogReadResolution(12);

  analogSetPinAttenuation(
    ACS_PIN,
    ADC_11db
  );

  analogSetPinAttenuation(
    X_PIN,
    ADC_11db
  );

  analogSetPinAttenuation(
    Y_PIN,
    ADC_11db
  );

  analogSetPinAttenuation(
    Z_PIN,
    ADC_11db
  );

  // ------------------------------
  // PWM SETUP - ESP32 CORE 3.x
  // ------------------------------

  if (!ledcAttach(ENA, PWM_FREQ, PWM_RESOLUTION)) {

    Serial.println("PWM initialization FAILED!");

    while (true) {
      delay(1000);
    }
  }

  // ------------------------------
  // ENCODER INTERRUPT
  // ------------------------------

  attachInterrupt(
    digitalPinToInterrupt(ENCODER_A),
    encoderISR,
    RISING
  );

  // ------------------------------
  // DHT11
  // ------------------------------

  dht.begin();

  // ------------------------------
  // MOTOR STOPPED AT STARTUP
  // ------------------------------

  setMotorSpeed(0);

  motorRunning = false;

  Serial.println();
  Serial.println("================================");
  Serial.println("     SMART INDUSTRIAL MACHINE");
  Serial.println("================================");

  Serial.println("Motor is STOPPED.");
  Serial.println("Press BUTTON to START / STOP.");

  // ------------------------------
  // ACS712 CALIBRATION
  // ------------------------------

  Serial.println("ACS712 Calibration...");
  Serial.println("Motor must be STOPPED!");

  delay(1500);

  zeroVoltage = calibrateACS();

  Serial.print("Zero Voltage: ");
  Serial.print(zeroVoltage, 3);
  Serial.println(" V");

  Serial.println("ACS Calibration completed!");

  // ------------------------------
  // WIFI
  // ------------------------------

  connectWiFi();

  // ------------------------------
  // MQTT
  // ------------------------------

  client.setServer(mqtt_server, mqtt_port);
  client.setBufferSize(512);

  connectMQTT();

  previousTime = millis();

  Serial.println("==========================");
  Serial.println("Temperature + Vibration");
  Serial.println("RPM + Current");
  Serial.println("START / STOP");
  Serial.println("LED + BUZZER ALARM");
  Serial.println("==========================");
}

// =====================================
// 28. MAIN LOOP
// =====================================

void loop() {

  // Check button
  handleMotorButton();

  // WiFi connection
  if (WiFi.status() != WL_CONNECTED) {

    connectWiFi();
  }

  // MQTT connection
  if (!client.connected()) {

    connectMQTT();
  }

  client.loop();

  // Read temperature
  readTemperature();

  // Update temperature alarm immediately
  updateAlarmOutputs();

  // Calculate vibration
  // Update RPM and current
  // Control LEDs and buzzer
  // Publish all measurements
  processVibration();

  // Check button again
  handleMotorButton();

  client.loop();
}
