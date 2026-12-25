#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>
#include "ble_space_key.h"

// =====================================================
// OBJECTS
// =====================================================

Adafruit_MPU6050 mpu;

BleSpaceKey bleKeyboard(
  "Oar Row Controller",
  "ESP32",
  100
);

// =====================================================
// SETTINGS
// =====================================================

// Row detection threshold.
// Increase if false detections occur.
// Decrease if strokes are not detected.
float ROW_THRESHOLD = 2.2;

// Minimum time between two rowing detections
unsigned long STROKE_COOLDOWN = 450;

// Sensor sampling period
// 10 ms = 100 Hz
unsigned long SAMPLE_INTERVAL = 10;

// Moving-average filter
const int FILTER_SIZE = 5;

// =====================================================
// VARIABLES
// =====================================================

float motionBuffer[FILTER_SIZE];

int bufferIndex = 0;

float previousSignal = 0;
float currentSignal = 0;

unsigned long lastSample = 0;
unsigned long lastStroke = 0;

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("      OAR ROW CONTROLLER");
  Serial.println("================================");

  // ---------------------------------------------------
  // I2C
  // ---------------------------------------------------

  Wire.begin(21, 22);

  Serial.println("Initializing MPU6050...");

  // ---------------------------------------------------
  // MPU6050
  // ---------------------------------------------------

  if (!mpu.begin()) {

    Serial.println("ERROR: MPU6050 not detected!");

    Serial.println("Check wiring:");
    Serial.println("SDA -> GPIO 21");
    Serial.println("SCL -> GPIO 22");
    Serial.println("VCC -> 3.3V");
    Serial.println("GND -> GND");

    while (1) {
      delay(1000);
    }
  }

  Serial.println("MPU6050 detected.");

  // ---------------------------------------------------
  // MPU6050 SETTINGS
  // ---------------------------------------------------

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  mpu.setGyroRange(MPU6050_RANGE_500_DEG);

  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("MPU6050 configured.");

  // ---------------------------------------------------
  // CLEAR FILTER BUFFER
  // ---------------------------------------------------

  for (int i = 0; i < FILTER_SIZE; i++) {
    motionBuffer[i] = 0;
  }

  // ---------------------------------------------------
  // BLE KEYBOARD
  // ---------------------------------------------------

  Serial.println("Starting BLE keyboard...");

  bleKeyboard.begin();

  Serial.println("BLE keyboard started.");

  Serial.println();
  Serial.println("Pair the laptop with:");
  Serial.println("Oar Row Controller");

  Serial.println();
  Serial.println("Waiting for BLE connection...");
}

// =====================================================
// LOOP
// =====================================================

void loop() {

  // ---------------------------------------------------
  // SENSOR TIMING
  // ---------------------------------------------------

  if (millis() - lastSample < SAMPLE_INTERVAL) {
    return;
  }

  lastSample = millis();

  // ---------------------------------------------------
  // READ MPU6050
  // ---------------------------------------------------

  sensors_event_t accel;
  sensors_event_t gyro;
  sensors_event_t temp;

  mpu.getEvent(
    &accel,
    &gyro,
    &temp
  );

  // ---------------------------------------------------
  // ACCELERATION VALUES
  // ---------------------------------------------------

  float ax = accel.acceleration.x;
  float ay = accel.acceleration.y;
  float az = accel.acceleration.z;

  // ---------------------------------------------------
  // TOTAL ACCELERATION
  // ---------------------------------------------------

  float accelerationMagnitude =
    sqrt(
      ax * ax +
      ay * ay +
      az * az
    );

  // ---------------------------------------------------
  // REMOVE GRAVITY
  // ---------------------------------------------------

  float motionSignal =
    fabs(accelerationMagnitude - 9.81);

  // ---------------------------------------------------
  // MOVING AVERAGE FILTER
  // ---------------------------------------------------

  motionBuffer[bufferIndex] = motionSignal;

  bufferIndex++;

  if (bufferIndex >= FILTER_SIZE) {
    bufferIndex = 0;
  }

  float filteredSignal = 0;

  for (int i = 0; i < FILTER_SIZE; i++) {
    filteredSignal += motionBuffer[i];
  }

  filteredSignal =
    filteredSignal / FILTER_SIZE;

  currentSignal = filteredSignal;

  // ---------------------------------------------------
  // BLE STATUS
  // ---------------------------------------------------

  static unsigned long lastStatus = 0;

  if (millis() - lastStatus > 500) {

    lastStatus = millis();

    Serial.print("Motion: ");
    Serial.print(currentSignal, 2);

    Serial.print(" | BLE: ");

    if (bleKeyboard.isConnected()) {
      Serial.println("CONNECTED");
    }
    else {
      Serial.println("WAITING");
    }
  }

  // ---------------------------------------------------
  // ROW DETECTION
  // ---------------------------------------------------

  bool risingEdge =
    currentSignal > ROW_THRESHOLD &&
    previousSignal <= ROW_THRESHOLD;

  // ---------------------------------------------------
  // COOLDOWN
  // ---------------------------------------------------

  bool cooldownComplete =
    millis() - lastStroke >
    STROKE_COOLDOWN;

  // ---------------------------------------------------
  // ROW DETECTED
  // ---------------------------------------------------

  if (
    risingEdge &&
    cooldownComplete &&
    bleKeyboard.isConnected()
  ) {

    Serial.println();
    Serial.println("********************************");
    Serial.println("       ROW DETECTED!");
    Serial.println("       SPACE SENT");
    Serial.println("********************************");
    Serial.println();

    // -------------------------------------------------
    // SEND SPACE KEY
    // -------------------------------------------------

    bleKeyboard.sendSpace();

    // -------------------------------------------------
    // SAVE TIME
    // -------------------------------------------------

    lastStroke = millis();
  }

  // ---------------------------------------------------
  // SAVE PREVIOUS SIGNAL
  // ---------------------------------------------------

  previousSignal = currentSignal;
}
