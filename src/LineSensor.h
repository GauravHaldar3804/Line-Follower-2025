#ifndef LINESENSOR_H
#define LINESENSOR_H

#include <Arduino.h>

class LineSensor {
public:
    LineSensor(int s0_pin, int s1_pin, int s2_pin, int s3_pin, int sig_pin);
    void begin();
    void calibrate(unsigned long duration_ms);
    void readSensors(int* sensorValues);
    bool isCalibrated();
    bool isCalibrating();
    int* getMinValues();
    int* getMaxValues();
    float getlineError();

private:
    const int _s0Pin;
    const int _s1Pin;
    const int _s2Pin;
    const int _s3Pin;
    const int _sigPin;
    int _sensorMin[8];
    int _sensorMax[8];
    bool _isCalibrated = false;
    bool _isCalibrating = false;

    void selectChannel(int channel);
    int mapValue(int value, int minVal, int maxVal);
};

#endif