# ESP32 Autonomous Line Follower Robot (Prototype V1)

High-performance dual-core OOP firmware for an ESP32-based autonomous line follower robot, built with PlatformIO and the Arduino/ESP-IDF framework.

## Hardware Platform
* **MCU:** ESP32 DOIT DevKit V1 (240 MHz dual-core Xtensa LX6)
* **Motor Driver:** TB6612FNG Dual H-Bridge driven via ESP32 **Hardware MCPWM (20 kHz)**
* **Sensor Array:** SmartElex RLS-08 8-channel digital IR array (powered at **5V** from LM2596 `OUT+` so LM324 comparator outputs sit cleanly at `~3.3V–3.5V`)
* **Power Architecture:** Dual-switch isolation — **Master Switch** powers `LM2596` (`~5.0V` $\rightarrow$ ESP32 `VIN` & `RLS-08 +5V`), **Motor Switch** isolates `TB6612FNG VMOT`

### Pinout Summary

| Subsystem | Pin / Channel | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **Left Motor (A)** | `PWMA`, `AIN1`, `AIN2` | `25`, `26`, `27` | MCPWM Unit 0 Timer 0 (`AO1/AO2`) |
| **Right Motor (B)** | `PWMB`, `BIN1`, `BIN2` | `16`, `17`, `18` | MCPWM Unit 0 Timer 1 (`BO1/BO2`) |
| **IR Array (`D1..D8`)** | Right (`D1`) $\rightarrow$ Left (`D8`) | `36, 39, 34, 35, 32, 33, 21, 19` | `1` = black line, `0` = white floor (`D7/D8` on `21/19`) |
| **Indicators** | `STATUS_LED`, `BUZZER` | `4`, `5` | Non-blocking state LED & checkpoint/lock chirp |

> See [docs/brain.md](docs/brain.md) for full power routing, hub wiring, and mathematical control models.

---

## Software Architecture (Dual-Core FreeRTOS AMP)

```text
include/
├── RobotConfig.h        # Central pins, speeds, PD constants, and nav flags
├── Secrets.h.example    # Template for git-ignored include/Secrets.h
├── SensorArray.h        # 8-channel digital IR reader & weighted error
├── MotorController.h    # 20 kHz hardware MCPWM TB6612FNG driver
├── PIDController.h      # Closed-loop PD controller
├── StateNavigator.h     # Tracking, 90° Vault lock, edge-assist, checkpoints
├── WiFiOTA.h            # Lazy-bind Wi-Fi + ArduinoOTA w/ emergency brake
├── TeleplotDash.h       # Core 1 -> Core 0 lock-protected telemetry snapshot
└── WebTelemetry.h       # Core 0 live browser dashboard (http://<ip>/)
scripts/
└── auto_upload.py       # 2-second Wi-Fi OTA probe with automatic USB fallback
```

* **Core 1 (1 kHz Deterministic Control Loop via `vTaskDelayUntil`):**
  `SensorArray` $\rightarrow$ `StateNavigator` (PD steering, outer-sensor reverse edge assist, 90° Vault junction lock + Wait-for-White tank turn) $\rightarrow$ `MotorController` (20 kHz MCPWM).
* **Core 0 (Communications & Telemetry):**
  `WiFiOTA` (with `MotorController::emergencyStop()` hook), `WebTelemetry` live dashboard (`http://<robot-ip>/`), Teleplot Serial stream (`33 Hz`), and `STATUS_LED` patterns.

---

## Setup & Wireless Workflow

1. **Create Local Credentials (Git-Ignored):**
   Copy `include/Secrets.h.example` to `include/Secrets.h` and fill in your Wi-Fi/hotspot credentials and OTA password.
2. **Optional Local OTA Target Override (Git-Ignored):**
   Create `platformio_override.ini`:
   ```ini
   [env:esp32doit-devkit-v1]
   custom_ota_ip = 192.168.137.5
   custom_ota_host = line-follower-robot.local
   custom_ota_auth = YOUR_OTA_PASSWORD
   ```
3. **Upload (`→`):**
   `scripts/auto_upload.py` probes `custom_ota_ip` / `custom_ota_host` for ~2 seconds: if online, it flashes wirelessly over `espota`; if offline, it falls back automatically to wired USB (`esptool` at `921600` baud).
4. **Live Browser Telemetry:**
   Once connected to Wi-Fi, open `http://<robot-ip>/` (or `http://line-follower-robot.local/`) to view all 8 sensors, state, error, PD correction, wheel PWMs, and loop frequency in real time.

---

## Repository Branches

| Branch | Purpose |
| :--- | :--- |
| **`main`** | Active clean OOP rewrite (currently at Prototype V1) |
| **`prototype/v1-stable`** | Frozen backup snapshot of verified Prototype V1 (`v1.0-prototype`) |
| **`archive/vibecoded-v6.1`** | Legacy prototype baseline (`v6.1-vibecoded`) |
| **`test/motors`** | Bench polarity & floor drift calibration test |
| **`test/sensors`** | Wireless 8-channel IR sensor web monitor |
| **`test/esp32-pins`** | Bare-board 17-pin ESP32 silicon & 3.3V header tester |
| **`study`** | Beginner-commented Milestone 1 learning edition (`docs/study_guide.md`) |

---

## Prototype V1 Field Notes (Next Tuning Targets for V2)
* **Uneven Track Surfaces:** Brief (`10–40 ms`) all-white sensor dropouts over glossy paper ripples currently reset straight to `IDLE` when `TANK_SPIN_ON_LINE_LOSS = false`. Adding a short coast/debounce grace window (`~60–100 ms`) before braking will carry smoothly across minor paper bumps.
* **Left vs. Right Turn Symmetry:** Right turns felt slightly faster than left turns on smooth curves; re-running `test/motors` (`FLOOR_DRIFT`) on a flat floor will verify whether `LEFT_CALIBRATION` / `RIGHT_CALIBRATION` needs fine-tuning beyond `1.00 / 0.98`.
