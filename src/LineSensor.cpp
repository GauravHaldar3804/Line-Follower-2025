#include "LineSensor.h"
#include <SparkFun_TB6612.h>

// External motor instances defined in main.cpp
extern Motor motor1;
extern Motor motor2;

LineSensor::LineSensor(int s0_pin, int s1_pin, int s2_pin, int s3_pin, int sig_pin)
    : _s0Pin(s0_pin), _s1Pin(s1_pin), _s2Pin(s2_pin), _s3Pin(s3_pin), _sigPin(sig_pin) {}

void LineSensor::begin() {
    pinMode(_s0Pin, OUTPUT);
    pinMode(_s1Pin, OUTPUT);
    pinMode(_s2Pin, OUTPUT);
    pinMode(_s3Pin, OUTPUT);
    pinMode(_sigPin, INPUT);
}

void LineSensor::selectChannel(int channel) {
    digitalWrite(_s0Pin, bitRead(channel, 0));
    digitalWrite(_s1Pin, bitRead(channel, 1));
    digitalWrite(_s2Pin, bitRead(channel, 2));
    digitalWrite(_s3Pin, bitRead(channel, 3));
}

int LineSensor::mapValue(int value, int minVal, int maxVal) {
    if (maxVal == minVal) return 0;
    int mapped = map(value, minVal, maxVal, 1000, 0);
    return constrain(mapped, 0, 1000);
}

void LineSensor::calibrate(unsigned long duration_ms) {
    delay(100); // Short delay before starting
    motor1.drive(150);
    motor2.drive(-150);
    _isCalibrated = false;
    _isCalibrating = true;
    unsigned long startTime = millis();

    for (int i = 0; i < 8; i++) {
        _sensorMin[i] = 4095;
        _sensorMax[i] = 0;
    }

    while (millis() - startTime < duration_ms) {
        for (int i = 0; i < 8; i++) {
            selectChannel(i);
            delayMicroseconds(10);
            int value = analogRead(_sigPin);
            if (value < _sensorMin[i]) _sensorMin[i] = value;
            if (value > _sensorMax[i]) _sensorMax[i] = value;
        }
    }

    for (int i = 0; i < 8; i++) {
        int range = _sensorMax[i] - _sensorMin[i];
        _sensorMin[i] = _sensorMin[i] + (range * 0.20);
        _sensorMax[i] = _sensorMax[i] - (range * 0.25);
    }

    _isCalibrated = true;
    _isCalibrating = false;
    motor1.drive(0);
    motor2.drive(0);
}

void LineSensor::readSensors(int* sensorValues) {
    for (int i = 0; i < 8; i++) {
        selectChannel(i);
        delayMicroseconds(10);
        int rawValue = analogRead(_sigPin);
        sensorValues[i] = mapValue(rawValue, _sensorMin[i], _sensorMax[i]);
    }
}

bool LineSensor::isCalibrated() {
    return _isCalibrated;
}

bool LineSensor::isCalibrating() {
    return _isCalibrating;
}

int* LineSensor::getMinValues() {
    return _sensorMin;
}

int* LineSensor::getMaxValues() {
    return _sensorMax;
}

float LineSensor::getlineError() {
    int sensorValues[8];
    readSensors(sensorValues);

    float weightedSum = 0;
    long sumOfValues = 0;
    float error = 0;

    const float weights[] = {-3.5, -2.5, -1.5, -0.5, 0.5, 1.5, 2.5, 3.5};

    for (int i = 0; i < 8; i++) {
        weightedSum += sensorValues[i] * weights[i];
        sumOfValues += sensorValues[i];
    }
    if (sumOfValues > 0) {
        float position = weightedSum / (float)sumOfValues;
        float maxWeight = 3.5;
        error = constrain(position / maxWeight, -1.0, 1.0);
    } else {
        error = 0; // No line detected
    }

    return error;
}