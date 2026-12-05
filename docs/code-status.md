# Code Status & Capabilities

**Current Milestone:** `V1 — Verified Curves & 90° Corners Runner`  
**Backup Snapshot:** Branch `prototype/v1-stable` / Tag `v1.0-prototype`

Rather than thinking of this as "just a V1 prototype", this firmware is a **verified continuous track runner** for standard black-on-white closed loops with smooth curves and 90-degree turns.

---

## What the Code Can Handle Right Now

| Feature / Scenario | Status | Notes |
| :--- | :--- | :--- |
| **Straightaways & smooth curves (Oval / Track 1)** | Verified | Stable at `BASE_SPEED = 130` (`Kp = 2.0`, `Kd = 14.0`) |
| **90° Left & Right turns (Track 2)** | Verified | Completes 5–6+ consecutive turns in both directions |
| **Symmetric sharp turns (Edge Assist)** | Verified | Reverses inner wheel (`-180` / `+220`) when center sensors leave the line |
| **90° Vault + Wait-for-White turns** | Verified | Latches on `>= 3` side sensors, drives across, then tank-spins (`145`) onto the new leg |
| **20 kHz silent motor drive** | Verified | ESP32 Hardware MCPWM eliminates audible low-frequency PWM whine |
| **Wireless OTA + Emergency Stop** | Verified | Motors short-brake automatically before OTA flashing starts |
| **Live Web Telemetry Dashboard** | Verified | Real-time sensor bar, state, error, PD output, and wheel PWM at `http://<ip>/` |

---

## Built-In Modes (Disabled by Default in V1)

These features exist in [RobotConfig.h](../include/RobotConfig.h) and can be toggled without rewriting navigation logic:

* **Line-Loss 180° / Blind Spin (`TANK_SPIN_ON_LINE_LOSS = false`):**  
  Currently off so accidental off-track lifts brake calmly to `IDLE`. Turning it `true` spins in place toward the last seen line side (`SPIN_SPEED = 145`) for up to `1000 ms` (`LINE_LOSS_TIMEOUT_MS`).
* **Post-90° Inspection Pause (`STOP_AFTER_90_TURN_MS = 0`):**  
  Set above `0` (e.g. `1000`) to pause into `HOLD_STOP` after each 90° turn for bench/track inspection; `0` keeps continuous racing active.
* **Wide-Bar Checkpoint Beep (`CHECKPOINT_SENSORS = 7`):**  
  Chirps the buzzer for `60 ms` whenever 7 or more sensors detect black simultaneously.

---

## Known Limitations (Planned for V2)

1. **All-White Dropouts on Uneven Paper (`10–40 ms` bumps):**  
   When `TANK_SPIN_ON_LINE_LOSS` is `false`, even a brief surface ripple where all 8 sensors read white drops the bot straight to `IDLE` (short-brake). V2 needs a ~60–100 ms coast/grace window before stopping.
2. **Slight Left vs. Right Curve Asymmetry:**  
   Right turns felt marginally faster than left turns on Track 1. `LEFT_CALIBRATION` (`1.00`) and `RIGHT_CALIBRATION` (`0.98`) may need fine-tuning on a flat test strip.
3. **Hardcoded Left-First Junction Priority:**  
   At T-junctions or cross-intersections (`>= 3` sensors on both sides), Left is always chosen first.
4. **No Advanced Competition Track Features Yet:**  
   Dashed-line gap bridging, acute (`< 90°`) hairpins, dead-end 180° maze U-turns (when spin recovery is off), and dynamic straightaway speed boost are not implemented yet.
