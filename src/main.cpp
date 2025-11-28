#include <Arduino.h>
#include <SparkFun_TB6612.h>
#include <Adafruit_INA219.h>
#include "WiFiCredentials.h"
#include "LineSensor.h"
#include "RobotWeb.h"
#include "RobotVariables.h"

// ====================================================================
// Motor Driver Configuration
// ====================================================================
const int PWMA = 15;
const int AIN1 = 4;
const int AIN2 = 2;
const int PWMB = 23;
const int BIN1 = 18;
const int BIN2 = 19;
const int STBY = 5;

const int offsetA = 1;
const int offsetB = 1;

Motor motor1 = Motor(AIN2, AIN1, PWMA, offsetA, STBY);
Motor motor2 = Motor(BIN1, BIN2, PWMB, offsetB, STBY);

// ====================================================================
// INA219 Current Sensor Configuration
// ====================================================================
Adafruit_INA219 ina219;

// ====================================================================
// Object Instantiation
// ====================================================================
const int S0_PIN = 25;
const int S1_PIN = 33;
const int S2_PIN = 32;
const int S3_PIN = 26;
const int SIG_PIN = 34;
const int BUTTON_PIN = 12; // Button on D12

int motorSpeed = 90;
int maxMotorSpeed = 255;

// PID Variables
float Kp = 30;
float Ki = 0;
float Kd = 15;
float error = 0;
float previousError = 0;
float sumOfErrors = 0;
const float integralLimit = 100; // Prevent integral windup
bool PID = true;
bool useFuzzyLogic = true; // Toggle fuzzy logic vs. web-tuned gains

// Global control variables
bool robot_enabled = false;
bool is_calibrating = false;

// Button handling variables
bool lastButtonState = HIGH; // Pull-up, so HIGH is not pressed
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_DELAY = 50; // 50ms debounce
unsigned long lastPressTime = 0;
const unsigned long DOUBLE_PRESS_WINDOW = 300; // 300ms for double press
int pressCount = 0;

// ---------------- Button setup ----------------
#define BUTTON_PIN 12

unsigned long pressStart = 0;
bool buttonPressed = false;

bool waitingForDouble = false;
unsigned long lastClickTime = 0;

// ---------------- Timing thresholds ----------------
#define DOUBLE_CLICK_MS 500   // Max gap between 2 taps
#define LONG_PRESS_MS   1000  // Hold time for long press

LineSensor lineSensor(S0_PIN, S1_PIN, S2_PIN, S3_PIN, SIG_PIN);
// RobotWeb robotWeb;

void fuzzyAdjustment(float E, float dE) {
    // Hysteresis thresholds to prevent rapid switching
    static float lastKp = 40, lastKd = 20, lastKi = 1;
    const float kpHysteresis = 0.05, kdHysteresis = 0.03;

    // Speed scaling (motorSpeed range 0–255)
    float speedFactor = 1.0 - (motorSpeed / 255.0 * 0.3); // Reduce gains by up to 30%

    // Kp: Interpolate between 25 (small error) and 60 (large error)
    float absE = abs(E);
    float kp;
    if (absE > 0.7) {
        kp = 60;
    } else if (absE > 0.3) {
        kp = lastKp + (absE - 0.3) / (0.7 - 0.3) * (60 - lastKp); // Linear interpolation
    } else {
        kp = lastKp;
    }
    // Apply hysteresis and speed scaling
    if (abs(kp - lastKp) > kpHysteresis) {
        Kp = kp * speedFactor;
        lastKp = Kp;
    } else {
        Kp = lastKp;
    }

    // Kd: Interpolate between 10 (small dE) and 35 (large dE)
    float absDE = abs(dE);
    float kd;
    if (absDE > 0.5) {
        kd = 35;
    } else if (absDE > 0.2) {
        kd = lastKd + (absDE - 0.2) / (0.5 - 0.2) * (35 - lastKd);
    } else {
        kd = lastKd;
    }
    // Apply hysteresis and speed scaling
    if (abs(kd - lastKd) > kdHysteresis) {
        Kd = kd * speedFactor;
        lastKd = Kd;
    } else {
        Kd = lastKd;
    }

    // Ki: Enable only for small, stable errors
    if (absE < 0.3 && absDE < 0.1) {
        Ki = 0.5 * speedFactor;
        lastKi = Ki;
    } else {
        Ki = lastKi;
        lastKi = Ki;
    }
}

void handleButton(){
    int buttonState = digitalRead(BUTTON_PIN);

  // Detect button press
  if (buttonState == LOW && !buttonPressed) {
    pressStart = millis();
    buttonPressed = true;
   
  }

  // Detect button release
  if (buttonState == HIGH && buttonPressed) {
    unsigned long pressDuration = millis() - pressStart;

    if (pressDuration >= LONG_PRESS_MS) {
      Serial.println("Long Press");
      waitingForDouble = false; // Ignore double-click after long press
    } else {
      if (waitingForDouble && (millis() - lastClickTime <= DOUBLE_CLICK_MS)) {
        Serial.println("Double Click");
        lineSensor.calibrate(8000);
     
        waitingForDouble = false;
      } else {
        waitingForDouble = true;
        lastClickTime = millis();
      }
    }

    buttonPressed = false;
  }

  // Confirm single click after timeout
  if (waitingForDouble && (millis() - lastClickTime > DOUBLE_CLICK_MS)) {
    Serial.println("Single Click");
     if (robot_enabled == false){
        robot_enabled = true;
        // robotWeb.setRobotEnabled(true);
    }
    else if (robot_enabled == true){
        robot_enabled = false;
        // robotWeb.setRobotEnabled(false);
    }
    
    waitingForDouble = false;
  }
}
// PID Control Function
void PIDcontrol() {
    int sensorValues[8];
    lineSensor.readSensors(sensorValues);
    error = lineSensor.getlineError();

    bool allSensorsOffLine = true;
    for (int i = 0; i < 8; i++) {
        if (sensorValues[i] > 300) { // Threshold for detecting line
            allSensorsOffLine = false;
            break;
        }
    }

    if (allSensorsOffLine) {
        PID = false;
    } else {
        PID = true;
    }

    if (PID == false) {
        int searchSpeed = 130; // Adjustable search speed
        if (previousError > 0) {
            Serial.println("Searching Left");
            motor1.drive(searchSpeed);
            motor2.drive(-searchSpeed);
        } else {
            Serial.println("Searching Right");
            motor1.drive(-searchSpeed);
            motor2.drive(searchSpeed);
        }
    } else {
        float dError = error - previousError;
        if (useFuzzyLogic) {
            fuzzyAdjustment(error, dError); // Apply fuzzy logic before PID
        }
        sumOfErrors += error; // Accumulate integral term
        sumOfErrors = constrain(sumOfErrors, -integralLimit, integralLimit); // Prevent windup
        float adjustedSpeed = (Kp * error) + (Kd * dError) + (Ki * sumOfErrors);
        previousError = error;

        int speedA = int(constrain(motorSpeed + adjustedSpeed, 0, maxMotorSpeed));
        int speedB = int(constrain(motorSpeed - adjustedSpeed, 0, maxMotorSpeed));

        motor1.drive(speedA);
        motor2.drive(speedB);
    }
}


void setup() {
    Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT_PULLUP); // Enable internal pull-up

    lineSensor.begin();
    // robotWeb.begin(SSID, Password, lineSensor, ina219);

    if (!ina219.begin()) {
        Serial.println("Failed to find INA219 chip");
        while (1) { delay(10); }
    }

    // Perform initial calibration if not already calibrated
    // if (!lineSensor.isCalibrated()) {
    //     robotWeb.sendStatusMessage("Calibration started at boot.");
    //     is_calibrating = true;
    //     lineSensor.calibrate(8000);
    //     is_calibrating = false;
    //     motor1.drive(0);
    //     motor2.drive(0);
    //     robotWeb.sendStatusMessage("Calibration complete!");
    // }
}

void loop() {
    // robotWeb.handleClient();
    // robotWeb.loop();
    handleButton();

    static unsigned long lastSensorUpdate = 0;
    static unsigned long lastBatteryUpdate = 0;

    if (millis() - lastSensorUpdate > 50) {
        if (lineSensor.isCalibrated() && !is_calibrating) {
            int sensorValues[8];
            lineSensor.readSensors(sensorValues);
            // robotWeb.sendSensorData(sensorValues);

            float error = lineSensor.getlineError();
            // robotWeb.sendErrorValue(error);
            Serial.printf("Line Error: %.2f\n", error);
        }
        lastSensorUpdate = millis();
    }

    if (millis() - lastBatteryUpdate > 1000) {
        // robotWeb.sendBatteryData();
        lastBatteryUpdate = millis();
    }

    if (is_calibrating || lineSensor.isCalibrating()) {
        // Motors are controlled by LineSensor::calibrate
    } else if (robot_enabled) {
        PIDcontrol();
    } else {
        motor1.drive(0);
        motor2.drive(0);
    }
}