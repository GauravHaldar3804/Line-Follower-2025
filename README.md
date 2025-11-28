# Line Follower (2025)

Short description

This project implements a line-following robot firmware for an ESP32 using PlatformIO and the Arduino framework. It includes motor control (TB6612FNG), a current sensor (INA219), and analog/digital line sensors with calibration and PID/fuzzy control.

Key features

- PID-based line following with optional fuzzy adjustments
- Web interface scaffolding (WebServer + WebSockets) for telemetry and tuning
- Motor control using SparkFun TB6612FNG library
- Current sensing with Adafruit INA219

Hardware / Wiring (high level)

- Board: ESP32 (board=esp32dev)
- Motor driver: TB6612FNG, PWMA=15, AIN1=4, AIN2=2, PWMB=23, BIN1=18, BIN2=19, STBY=5
- Line sensor analog inputs: S0=25, S1=33, S2=32, S3=26, SIG=34
- Button: GPIO12 (internal pull-up used)

Build & Run

This project uses PlatformIO. From the project root you can build and upload using the PlatformIO CLI or the VS Code PlatformIO extension.

Build and upload (PlatformIO CLI):

```bash
platformio run
platformio run --target upload
platformio device monitor --baud 115200
```

Notes about secrets

Wi-Fi credentials are expected in `Secrets/WiFiCredentials.h`. This file is included in `.gitignore` by convention and should not be committed to any public repository. Keep your SSID and password out of version control.

Dependencies

See `platformio.ini` for declared dependencies including:

- SparkFun TB6612FNG Motor Driver Library
- Adafruit INA219
- WebSockets
- ArduinoJson

Project layout

- `src/` — firmware source (see `src/README.md`)
- `include/` — public headers (see `include/README.md`)
- `lib/` — private libraries (see `lib/README.md`)
- `Secrets/` — local secret headers (not checked in)
- `test/` — unit tests (see `test/README.md`)

Troubleshooting

- If INA219 fails to initialize, check wiring and I2C connections.
- If motors don't respond, confirm STBY pin wiring and motor power.
- Use the serial monitor at 115200 for logs from `main.cpp`.

Licensing

Add your license and contributor guidelines here.
