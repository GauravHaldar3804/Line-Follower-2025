#ifndef ROBOTWEB_H
#define ROBOTWEB_H

#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

class LineSensor;
class Adafruit_INA219;

class RobotWeb {
public:
    RobotWeb();
    void begin(const char* ssid, const char* password, LineSensor& sensor, Adafruit_INA219& ina);
    void handleClient();
    void loop();
    void sendSensorData(int* sensorValues);
    void sendBatteryData();
    void sendStatusMessage(const char* message);
    void sendErrorValue(float error);
    void setRobotEnabled(bool enabled);
    void setCalibrating(bool calibrating);

private:
    WebServer _server;
    WebSocketsServer _websocket;
    JsonDocument _doc_tx;
    JsonDocument _doc_rx;
    
    LineSensor* _lineSensor;
    Adafruit_INA219* _ina219;

    void onWSevent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
};

#endif