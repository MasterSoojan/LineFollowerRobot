# Architecture

The firmware splits **real-time driving** and **Wi-Fi / telemetry** across the ESP32's two CPU cores so network traffic never stalls steering.

```text
  CORE 1 (Real-Time 1 kHz Loop)             CORE 0 (Background Comms)
  ------------------------------            -------------------------
  SensorArray::read()                       WiFiOTA (mDNS + OTA updates)
         │                                       └── calls MotorController::emergencyStop()
         ▼
  StateNavigator::step()                    WebTelemetry (http://<ip>/ dashboard)
         │                                  Teleplot Serial stream (33 Hz)
         ▼                                  Status LED state patterns
  MotorController::setSpeeds()
         │
         └──► TelemetryDash::publish() ──(spinlock)──► TelemetryDash::consume()
```

---

## Why Dual-Core?

Wi-Fi packets and HTTP page requests take unpredictable milliseconds to process. Running them on **Core 0** leaves **Core 1** dedicated strictly to `controlTask`, which wakes every `1 ms` via `vTaskDelayUntil` to sample sensors and update motor PWM deterministically.

Shared telemetry crosses cores through `TelemetryDash` using a `portMUX_TYPE` critical section (`TelemetrySnapshot`), so Core 1 never blocks waiting on Core 0.

---

## Module Map

| File Pair | Responsibility |
| :--- | :--- |
| [RobotConfig.h](../include/RobotConfig.h) | All pins, speeds, PD gains, and turn thresholds in one place |
| `SensorArray` | Reads the 8 IR channels (`D1..D8`) and computes weighted line error |
| `PIDController` | Computes bounded PD steering correction (`Kp * error + Kd * dError`) |
| `StateNavigator` | State machine (`IDLE`, `TRACKING`, `TURNING_90`, `RECOVERING`, `HOLD_STOP`) |
| `MotorController` | Drives the TB6612FNG at 20 kHz MCPWM with calibration and short-brake |
| `WiFiOTA` | Connects to Wi-Fi and handles OTA flashing with immediate motor cutoff |
| `WebTelemetry` | Serves the live browser dashboard (`/` and `/data` JSON endpoint) |
| `TeleplotDash` | Thread-safe Core 1 $\rightarrow$ Core 0 telemetry handoff and Serial Teleplot output |
