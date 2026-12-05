# Line Follower Robot - System Architecture & Knowledge Base ("The Brain")

> **Document Status:** Baseline Archive & Reverse-Engineering Reference  
> **Source Baseline:** Firmware V6.1 ("The Golden Restoration")  
> **Hardware Platform:** ESP32 DOIT DevKit V1 + TB6612FNG Driver + 8-Channel IR Array

---

## 1. System Overview

This autonomous line follower robot is engineered for competition-grade track following, 90-degree intersection handling, maze routing (Left-Hand Rule bias), and checkpoint reporting.

The robot combines high-frequency **Proportional-Derivative (PD) closed-loop steering** with a stateful **Zero-Delay Intersection Memory Engine** and **Wireless OTA (Over-The-Air) telemetry**.

---

## 2. Hardware Architecture & Pin Mapping

### 2.1 Microcontroller: ESP32 DOIT DevKit V1
* **Core Frequency:** 240 MHz dual-core Xtensa LX6
* **Flash:** 4MB
* **Logic Voltage:** 3.3V (IR array & TB6612FNG inputs accept 3.3V logic)

### 2.2 Power Distribution, Dual-Switch System & Wiring Hubs
*(Verified against `../Line Follower Robot Excel/Wirings.xlsx` — `TB6612FNG` & `Piece by Piece` sheets)*

* **Dual-Switch Power Backbone:**
  1. `Battery Pack (+)` $\rightarrow$ **Master Switch** (Pin 1 Input)
  2. **Master Switch** (Pin 2 Output) splits to:
     * `LM2596 Buck Converter (IN+)` $\rightarrow$ `OUT+` (tuned **5.02V–5.03V**) $\rightarrow$ `ESP32 VIN (5V)` **and** `RLS-08 VCC (+5V pin)` *(powers the LM324 comparators cleanly so outputs reach ~3.3V–3.5V instead of ~1.95V on 3.3V supply)*
     * **Motor Switch** (Pin 1 Input) $\rightarrow$ Pin 2 Output $\rightarrow$ `TB6612FNG VMOT` *(Isolated raw motor power — turning Motor Switch OFF lets you flash/test Wi-Fi safely without wheels spinning)*
* **3.3V Logic Power Hub:**
  * `ESP32 3V3` feeds:
    1. `TB6612FNG VCC` (internal logic supply)
    2. `TB6612FNG STBY` (pulled `HIGH` to keep driver active)
* **Common Ground Junction (6-Way Bundle):**
  * Direct main ground tying together: `Battery Pack (-)` (bypasses switches), `LM2596 IN-` & `OUT-`, `ESP32 GND`, `TB6612FNG GND`, `RLS-08 GND`, Status LED resistor `(-)`, and Buzzer `(-)`.
* **Motor Driver Outputs:**
  * `TB6612FNG AO1 / AO2` $\rightarrow$ **Left DC Motor**
  * `TB6612FNG BO1 / BO2` $\rightarrow$ **Right DC Motor**

### 2.3 Pinout Table

| Function | Pin Name | ESP32 GPIO | Direction | Description |
| :--- | :--- | :--- | :--- | :--- |
| **Left Motor Speed** | `PWMA` | `GPIO 25` | Output (PWM) | Motor A PWM speed control (0–255) |
| **Left Motor Dir 1** | `AIN1` | `GPIO 26` | Output (Digital) | Motor A Direction Bit 1 |
| **Left Motor Dir 2** | `AIN2` | `GPIO 27` | Output (Digital) | Motor A Direction Bit 2 |
| **Right Motor Speed** | `PWMB` | `GPIO 16` (RX2) | Output (PWM) | Motor B PWM speed control (0–255) |
| **Right Motor Dir 1** | `BIN1` | `GPIO 17` (TX2) | Output (Digital) | Motor B Direction Bit 1 |
| **Right Motor Dir 2** | `BIN2` | `GPIO 18` | Output (Digital) | Motor B Direction Bit 2 |
| **IR Sensor 1 (Far Right)** | `D1` | `GPIO 36` (VP) | Input (Digital) | Outer Right Sensor (Index 0) |
| **IR Sensor 2** | `D2` | `GPIO 39` (VN) | Input (Digital) | Mid-Right Sensor (Index 1) |
| **IR Sensor 3** | `D3` | `GPIO 34` | Input (Digital) | Inner Right Sensor (Index 2) |
| **IR Sensor 4 (Center Right)** | `D4` | `GPIO 35` | Input (Digital) | Center-Right Guidance Sensor (Index 3) |
| **IR Sensor 5 (Center Left)** | `D5` | `GPIO 32` | Input (Digital) | Center-Left Guidance Sensor (Index 4) |
| **IR Sensor 6** | `D6` | `GPIO 33` | Input (Digital) | Inner Left Sensor (Index 5) |
| **IR Sensor 7** | `D7` | `GPIO 21` | Input (Digital) | Mid-Left Sensor (Index 6; moved from 22) |
| **IR Sensor 8 (Far Left)** | `D8` | `GPIO 19` | Input (Digital) | Outer Left Sensor (Index 7; moved from 23) |
| **Status LED** | `BONUS_LED` | `GPIO 4` | Output (Digital) | Visual state indicator (with series resistor to Common Ground) |
| **Acoustic Alert** | `BUZZER_PIN` | `GPIO 5` | Output (Digital) | Non-blocking checkpoint beeper |

> [!IMPORTANT]
> **Sensor Array Orientation (Chassis vs. Spreadsheet Note):**  
> `Wirings.xlsx` labels `D1 (GPIO 36)` as "Far Left" and `D8 (GPIO 23)` as "Far Right" by module silkscreen/front-facing view. On the physically mounted robot (verified in V6.1 and Step 2/4 testing), `sensorPins[0]` (`D1` / `GPIO 36`) is on the **robot's FAR RIGHT**, and `sensorPins[7]` (`D8` / `GPIO 19`) is on the **robot's FAR LEFT**.  
> Digital Read value of `1` indicates line detected (black line on white floor).

---

## 3. Mathematical & Control Models

### 3.1 Sensor Weighting & Error Calculation
Error is calculated as a weighted sum across all 8 sensors:

$$\text{weights} = [-40, -30, -20, -10, 10, 20, 30, 40]$$

$$\text{Error} = \sum_{i=0}^{7} (\text{digitalRead}(sensorPins[i]) == \text{LINE}) \times \text{weights}[i]$$

* **Negative Error ($< 0$):** Line is under the right side $\rightarrow$ Robot steers right.
* **Positive Error ($> 0$):** Line is under the left side $\rightarrow$ Robot steers left.
* **Zero Error ($= 0$):** Robot is perfectly centered on the line.

### 3.2 PD Controller
The steering correction is computed using Proportional and Derivative terms:

$$P = \text{Error}$$
$$D = \text{Error} - \text{lastError}$$
$$\text{Correction} = (K_p \times P) + (K_d \times D)$$

**Current Proven Parameters (V6.1):**
* $K_p = 2.0$ (Proportional response for line tracking)
* $K_d = 14.0$ (Derivative damping to prevent oscillation)
* $\text{baseSpeed} = 130$ (Normal forward cruising speed out of 255)

### 3.3 Motor Compensation (Drift Balancing)
Physical DC motors do not have identical RPM curves. The calibration factors balance them:
* `leftCalibration = 1.00`
* `rightCalibration = 0.98` (Right motor was mechanically ~2% faster)

$$\text{leftMotorPWM} = (\text{baseSpeed} - \text{Correction}) \times \text{leftCalibration}$$
$$\text{rightMotorPWM} = (\text{baseSpeed} + \text{Correction}) \times \text{rightCalibration}$$

---

## 4. Key Algorithms & State Logic

### 4.1 Zero-Delay "Wait for White" Turn Engine
Traditional line followers use blocking `delay()` calls when hitting a 90° corner, causing loss of momentum and sensor blindness. 

**V6.1 Zero-Delay Logic:**
1. **Intersection Detection (The Vault):**
   * If $\ge 3$ left sensors activate: Lock `turnMemory = 50` (Left Turn).
   * If $\ge 3$ right sensors activate: Lock `turnMemory = -50` (Right Turn).
   * **Left-First Bias:** Left turns are evaluated before right turns to guarantee Left-Hand-Rule maze exit.
2. **Intersection Blindness:**
   * While passing across the intersection, force `error = 0` to drive straight through the junction until all sensors clear the tape.
3. **White Space Trigger:**
   * When `sensorsOnLine == 0` (robot clears the tape), it enters `isRecovering = true` and executes an in-place tank spin (`spinSpeed = 110`) in the direction recorded in `turnMemory`.
4. **Recovery Lock:**
   * The robot continues spinning until center sensors (pin 3 or 4) re-acquire the black line, then immediately switches back to normal PD tracking with zero time wasted.

### 4.2 Non-Blocking Checkpoint Audio Engine
* Checkpoints are wide horizontal transverse lines where $\ge 6$ sensors detect black simultaneously.
* Rather than calling `delay(150)` (which freezes motor PID updates), V6.1 uses an asynchronous timestamp:
  ```cpp
  if (sensorsOnLine >= 6) {
      beepUntil = millis() + 150;
  }
  if (millis() < beepUntil) {
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(BONUS_LED, HIGH);
  } else {
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(BONUS_LED, LOW);
  }
  ```

### 4.3 OTA Wireless Emergency Safety Brake
When uploading firmware wirelessly over WiFi via ArduinoOTA:
* The `ArduinoOTA.onStart()` callback immediately forces `analogWrite(PWMA, 0)` and `analogWrite(PWMB, 0)`.
* This prevents the robot from driving off the table/track while new code is transmitting.

---

## 5. Evolutionary History & Lessons Learned

| Iteration | Key Changes | Outcome / Retrospective |
| :--- | :--- | :--- |
| **V1 – V3** | Initial prototyping & basic thresholding | Heavy overshoot on curves; required memory state. |
| **V4** | Zero-delay "wait for white" introduced | First rock-solid run. Handled 90° turns without stopping. |
| **V5** | Added buzzer pin (GPIO 5) & checkpoint detector | Buzzer chirped intermittently; right-turn bias caused maze loops. |
| **V6** | Gauntlet Solver (Straight bulldozer push, in-air safety, color invert) | **Failed experiment:** Excessive `delay()` calls caused jerky movement and line loss. |
| **V7 LFR** | Barebones Left-First Rule experiment | **Bugged:** Sensor pin index was accidentally inverted (`i == 0 \|\| i == 1` marked as left). Stripped OTA. |
| **V6.1** | **The Golden Restoration** | Combined V4 smooth physics + non-blocking buzzer + Left-First bias. Cleanest and fastest legacy version. |
| **V6.2** | Instant Whip experiment | Attempted tank-turn `while()` loops with inverted weights; unverified and omitted checkpoints. |
| **V1.0** | **OOP Dual-Core Prototype V1** | Clean OOP rewrite on Core 1 (1 kHz) + Core 0 (OTA/WebTelemetry), 20 kHz MCPWM, RLS-08 powered at 5V (`D7/D8` on `21/19`), edge-assist reverse (`-180/+220`), and `StateNavigator` 90° Vault. Passed Oval and 5–6 turn L/R corners on Track 2. |

---

## 6. Implemented OOP Architecture (Prototype V1)

```text
include/
├── RobotConfig.h        # Central pinouts, speeds, PD constants, nav flags
├── Secrets.h.example    # Template for git-ignored Secrets.h
├── SensorArray.h        # RLS-08 8-channel reader, bitmask & weighted error
├── MotorController.h    # TB6612FNG 20 kHz MCPWM driver + emergencyStop()
├── PIDController.h      # Closed-loop PD steering controller
├── StateNavigator.h     # State machine (IDLE, TRACKING, TURNING_90, RECOVERING, HOLD_STOP)
├── WiFiOTA.h            # Lazy-bind Wi-Fi + ArduinoOTA w/ emergency brake hook
├── TeleplotDash.h       # Core 1 -> Core 0 spinlock telemetry snapshot & Teleplot
└── WebTelemetry.h       # Core 0 live HTTP dashboard (http://<ip>/)
scripts/
└── auto_upload.py       # 2s Wi-Fi OTA probe with automatic USB fallback
```

### V1 Prototype Field Notes & V2 Roadmap:
1. **Hardware Discoveries Locked In:**
   * Powering SmartElex `RLS-08` at `3.3V` caused LM324 comparator outputs to cap at `~1.95V` (below CPU-bank GPIO `V_IH`, leaving `D7/D8` stuck at `0`). Moving `RLS-08 +5V` to `LM2596 OUT+` (`~5.0V`) fixed all 8 channels cleanly.
   * `D7/D8` moved to `GPIO 21` and `GPIO 19` due to `D22/D23` perfboard socket issues.
2. **Uneven Track Surface Debounce (V2):** Brief dropouts (`activeCount == 0`) over curled/glossy paper ripples mid-straight currently trigger immediate `IDLE` brake; adding a `~60–100 ms` coast grace timer before braking will bridge surface ripples smoothly.
3. **Turn Speed Balance (V2):** Re-verify straight-line `LEFT_CALIBRATION` vs `RIGHT_CALIBRATION` (`1.00 / 0.98`) on a flat floor, as right turns felt slightly faster than left turns on the oval.
4. **Dynamic Calibration & Maze Memory (V2):** Optional power-on threshold routine and maze-path simplification.
