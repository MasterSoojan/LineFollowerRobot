# Motors (TB6612FNG + 20 kHz MCPWM)

Motor control runs through `MotorController` driving a **TB6612FNG Dual H-Bridge** with ESP32 Hardware MCPWM.

---

## Pinout & Polarity

| Channel | Signal | ESP32 GPIO | MCPWM Mapping |
| :--- | :--- | :--- | :--- |
| **Left Motor (A)** | `PWMA` | `GPIO 25` | `MCPWM_UNIT_0`, `MCPWM_TIMER_0` (`MCPWM0A`) |
| **Left Motor (A)** | `AIN1`, `AIN2` | `GPIO 26`, `GPIO 27` | Forward: `IN1=LOW, IN2=HIGH` |
| **Right Motor (B)** | `PWMB` | `GPIO 16` | `MCPWM_UNIT_0`, `MCPWM_TIMER_1` (`MCPWM1A`) |
| **Right Motor (B)** | `BIN1`, `BIN2` | `GPIO 17`, `GPIO 18` | Forward: `IN1=LOW, IN2=HIGH` |

* **Speed Range:** Signed `[-255, +255]`, where negative reverses the motor.
* **Calibration Multipliers:** `LEFT_CALIBRATION = 1.00f`, `RIGHT_CALIBRATION = 0.98f` in [RobotConfig.h](../include/RobotConfig.h).
* **Power Isolation:** `VMOT` sits behind a dedicated **Motor Switch**, separate from the **Master Switch** (`LM2596` 5V logic rail). You can test sensors and flash OTA safely with `Motor Switch` off.

---

## Why 20 kHz Hardware MCPWM?

* **No audible whine:** Default `ledc` / Arduino `analogWrite` frequencies sit in the audible range and create a high-pitched coil buzz ("mosquito sound") at low duty cycles. `20 kHz` (`PWM_FREQUENCY_HZ = 20000`) sits above human hearing.
* **Hardware-timed:** MCPWM runs in silicon independently of CPU interrupts, keeping Core 1 steering updates deterministic.

---

## Braking & Emergency Cutoff

* **Active Short-Brake (`brake()`):** Sets `IN1 = HIGH, IN2 = HIGH` with `0%` PWM duty instead of coasting. This stops wheels crisply when halting at `IDLE` or `HOLD_STOP`.
* **OTA Safety Hook (`emergencyStop()`):** Registered with `ArduinoOTA.onStart(...)` on Core 0. The moment a wireless upload begins, motors short-brake immediately and lock out further Core 1 speed updates until reboot.
