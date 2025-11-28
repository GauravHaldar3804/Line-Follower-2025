#include "RobotWeb.h"
#include "LineSensor.h"
#include <Adafruit_INA219.h>
#include <WiFi.h>
#include "RobotVariables.h"


String webpage = R"(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Robot Dashboard</title>
  <style>
    body { font-family: sans-serif; text-align: center; }
    .container { max-width: 800px; margin: auto; padding: 20px; }
    .sensors { margin-top: 20px; }
    .sensor-bar { height: 20px; background-color: #eee; border: 1px solid #ccc; margin-bottom: 5px; }
    .sensor-fill { height: 100%; background-color: #4CAF50; transition: width 0.2s; }
    .sensor-label { font-size: 14px; text-align: left; }
    .battery-stats { margin-top: 20px; border: 1px solid #ccc; padding: 10px; border-radius: 5px; }
    h2 { margin-bottom: 10px; }
    .controls { margin-top: 20px; }
    .control-button {
      padding: 10px 20px;
      font-size: 16px;
      cursor: pointer;
    }
    .pid-sliders {
      display: inline-block;
      text-align: left;
      margin: 10px;
    }
    .pid-sliders input[type="range"] {
      width: 100%;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>ESP32 Robot Dashboard</h1>
    <div class="controls">
      <button id="start-btn" class="control-button">START</button>
      <button id="stop-btn" class="control-button">STOP</button>
      <button id="calibrate-btn" class="control-button">Start Calibration</button>
      <p id="calibration-status"></p>
    </div>
    <div class="pid-controls">
      <h2>PID Tuning</h2>
      <div class="pid-sliders">
        <label for="kp-slider">Kp: <span id="kp-value">0.0</span></label><br>
        <input type="range" id="kp-slider" min="0" max="1" step="0.001" value="0.01">
      </div>
      <div class="pid-sliders">
        <label for="ki-slider">Ki: <span id="ki-value">0.0</span></label><br>
        <input type="range" id="ki-slider" min="0" max="0.1" step="0.0001" value="0">
      </div>
      <div class="pid-sliders">
        <label for="kd-slider">Kd: <span id="kd-value">0.0</span></label><br>
        <input type="range" id="kd-slider" min="0" max="0.5" step="0.001" value="0">
      </div>
      <div class="pid-sliders">
        <label for="speed-slider">Base Speed: <span id="speed-value">70</span></label><br>
        <input type="range" id="speed-slider" min="0" max="255" step="1" value="70">
      </div>
    </div>
    <div class="battery-stats">
      <h2>Battery Stats</h2>
      <p>Bus Voltage: <span id="bus-voltage">0</span> V</p>
      <p>Current: <span id="current">0</span> mA</p>
      <p>Load Voltage: <span id="load-voltage">0</span> V</p>
    </div>
    <div class="sensors">
      <h2>Line Sensor Readings (0-1000)</h2>
      <div id="sensor-bars"></div>
      <p>Weighted Error: <span id="error-value">0</span></p>
    </div>
  </div>
  <script>
    var Socket;
    function init() {
      Socket = new WebSocket("ws://" + window.location.hostname + ":81/");
      Socket.onmessage = function(event) {
        processCommand(event);
      };
      Socket.onopen = function(event) {
        console.log("WebSocket connection established.");
        sendPIDValues();
      };
      Socket.onclose = function(event) {
        console.log("WebSocket connection closed.");
      };
    }

    function processCommand(event) {
      var obj = JSON.parse(event.data);
      var type = obj.type;

      if (type === "sensor_data") {
        updateSensorBars(obj.values);
      } else if (type === "battery_data") {
        updateBatteryStats(obj.data);
      } else if (type === "calibration_status") {
        document.getElementById('calibration-status').textContent = obj.message;
      } else if (type === "error_value") {
        document.getElementById('error-value').textContent = obj.value;
      }
    }

    function updateSensorBars(values) {
      var container = document.getElementById('sensor-bars');
      container.innerHTML = '';
      for (var i = 0; i < values.length; i++) {
        var barContainer = document.createElement('div');
        var label = document.createElement('div');
        label.className = 'sensor-label';
        label.textContent = 'Sensor ' + (i+1) + ': ' + values[i];
        
        var bar = document.createElement('div');
        bar.className = 'sensor-bar';
        var fill = document.createElement('div');
        fill.className = 'sensor-fill';
        fill.style.width = (values[i] / 1000 * 100) + '%';
        bar.appendChild(fill);
        
        barContainer.appendChild(label);
        barContainer.appendChild(bar);
        container.appendChild(barContainer);
      }
    }

    function updateBatteryStats(data) {
      document.getElementById('bus-voltage').textContent = data.bus_voltage.toFixed(2);
      document.getElementById('current').textContent = data.current_mA.toFixed(2);
      document.getElementById('load-voltage').textContent = data.load_voltage.toFixed(2);
    }

    function sendPIDValues() {
      var msg = {
        type: "pid_update",
        kp: parseFloat(document.getElementById('kp-slider').value),
        ki: parseFloat(document.getElementById('ki-slider').value),
        kd: parseFloat(document.getElementById('kd-slider').value),
        speed: parseInt(document.getElementById('speed-slider').value)
      };
      Socket.send(JSON.stringify(msg));
    }
    
    var kpSlider = document.getElementById('kp-slider');
    kpSlider.oninput = function() {
      document.getElementById('kp-value').textContent = this.value;
      sendPIDValues();
    };

    var kiSlider = document.getElementById('ki-slider');
    kiSlider.oninput = function() {
      document.getElementById('ki-value').textContent = this.value;
      sendPIDValues();
    };

    var kdSlider = document.getElementById('kd-slider');
    kdSlider.oninput = function() {
      document.getElementById('kd-value').textContent = this.value;
      sendPIDValues();
    };
    
    var speedSlider = document.getElementById('speed-slider');
    speedSlider.oninput = function() {
      document.getElementById('speed-value').textContent = this.value;
      sendPIDValues();
    };

    var startBtn = document.getElementById('start-btn');
    startBtn.addEventListener('click', function() {
      var msg = { type: "start", value: true };
      Socket.send(JSON.stringify(msg));
    });

    var stopBtn = document.getElementById('stop-btn');
    stopBtn.addEventListener('click', function() {
      var msg = { type: "stop", value: true };
      Socket.send(JSON.stringify(msg));
    });

    var calibrateBtn = document.getElementById('calibrate-btn');
    calibrateBtn.addEventListener('click', function() {
      var msg = { type: "calibrate", value: true };
      Socket.send(JSON.stringify(msg));
    });

    window.onload = function(event) {
      init();
    };
  </script>
</body>
</html>
)";

RobotWeb::RobotWeb()
    : _server(80), _websocket(81) {}

void RobotWeb::begin(const char* ssid, const char* password, LineSensor& sensor, Adafruit_INA219& ina) {
    _lineSensor = &sensor;
    _ina219 = &ina;

    WiFi.begin(ssid, password);
    Serial.print("Establishing connection with ");
    Serial.println(ssid);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
    }
    Serial.println("\nConnected to WiFi network with IP address: " + WiFi.localIP().toString());

    _server.on("/", [this]() { _server.send(200, "text/html", webpage); });
    _server.begin();
    _websocket.begin();
    _websocket.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        onWSevent(num, type, payload, length);
    });
}

void RobotWeb::handleClient() {
    _server.handleClient();
}

void RobotWeb::loop() {
    _websocket.loop();
}

void RobotWeb::sendSensorData(int* sensorValues) {
    _doc_tx.clear();
    JsonArray values_arr = _doc_tx.createNestedArray("values");
    for (int i = 0; i < 8; ++i) {
        values_arr.add(sensorValues[i]);
    }
    _doc_tx["type"] = "sensor_data";
    String jsonString;
    serializeJson(_doc_tx, jsonString);
    _websocket.broadcastTXT(jsonString);
}

void RobotWeb::sendBatteryData() {
    _doc_tx.clear();
    JsonObject data_obj = _doc_tx.createNestedObject("data");
    data_obj["bus_voltage"] = _ina219->getBusVoltage_V();
    data_obj["current_mA"] = _ina219->getCurrent_mA();
    data_obj["load_voltage"] = _ina219->getBusVoltage_V() + (_ina219->getShuntVoltage_mV() / 1000);
    _doc_tx["type"] = "battery_data";
    String jsonString;
    serializeJson(_doc_tx, jsonString);
    _websocket.broadcastTXT(jsonString);
}

void RobotWeb::sendStatusMessage(const char* message) {
    _doc_tx.clear();
    _doc_tx["type"] = "calibration_status";
    _doc_tx["message"] = message;
    String jsonString;
    serializeJson(_doc_tx, jsonString);
    _websocket.broadcastTXT(jsonString);
}

void RobotWeb::sendErrorValue(float error) {
    _doc_tx.clear();
    _doc_tx["type"] = "error_value";
    _doc_tx["value"] = error;
    String jsonString;
    serializeJson(_doc_tx, jsonString);
    _websocket.broadcastTXT(jsonString);
}

void RobotWeb::setRobotEnabled(bool enabled) {
    robot_enabled = enabled;
}

void RobotWeb::setCalibrating(bool calibrating) {
    is_calibrating = calibrating;
}

void RobotWeb::onWSevent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            Serial.println("Client Connected");
            break;
        case WStype_DISCONNECTED:
            Serial.println("Client Disconnected");
            break;
        case WStype_TEXT:
            DeserializationError error = deserializeJson(_doc_rx, payload);
            if (error) {
                Serial.println("Deserialization error");
                return;
            }
            const char* commandType = _doc_rx["type"];
            if (strcmp(commandType, "calibrate") == 0) {
                setCalibrating(true);
                sendStatusMessage("Calibration started. Motors will spin. Move sensors over lines.");
                _lineSensor->calibrate(8000);
                setCalibrating(false);
                sendStatusMessage("Calibration complete!");
            } else if (strcmp(commandType, "start") == 0) {
                setRobotEnabled(true);
                sendStatusMessage("Robot is enabled.");
            } else if (strcmp(commandType, "stop") == 0) {
                setRobotEnabled(false);
                sendStatusMessage("Robot is disabled.");
            } else if (strcmp(commandType, "pid_update") == 0) {
                Kp = _doc_rx["kp"];
                Ki = _doc_rx["ki"];
                Kd = _doc_rx["kd"];
                motorSpeed = _doc_rx["speed"];
                Serial.printf("PID Updated - Kp: %.3f, Ki: %.3f, Kd: %.3f, Speed: %d\n", Kp, Ki, Kd, motorSpeed);
            }
            break;
    }
}