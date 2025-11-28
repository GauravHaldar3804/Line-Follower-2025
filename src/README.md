# src/

This folder contains the firmware source for the line follower robot.

Files of interest

- `main.cpp` — application entry. Instantiates motor drivers, INA219, `LineSensor`, and contains the PID/fuzzy control loop and button handling.
- `LineSensor.h` / `LineSensor.cpp` — driver for the line sensor array. Provides calibration, raw sensor reads, and `getlineError()` which returns the line position error used by the controller.
- `RobotWeb.h` / `RobotWeb.cpp` — (optional) web server and WebSocket support for telemetry, tuning and control.
- `RobotVariables.h` — extern declarations for tuning variables like `Kp`, `Ki`, `Kd`, and `motorSpeed`.

Runtime behavior

- On boot `main.cpp` initializes sensors and INA219. If calibration is required the code can run a calibration routine.
- A single push-button (GPIO12) supports single click (toggle enabled), double click (start calibration), and long press (reserved for future actions).
- When enabled the main loop calls `PIDcontrol()` regularly to follow the line using sensor input and motor outputs.

Configuration

- Adjust PID gains and motor pins in `main.cpp`.
- Board and framework settings are in `platformio.ini`.
