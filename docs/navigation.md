# Navigation & Tuning

Navigation is handled every `1 ms` inside `StateNavigator::step()`. It combines smooth PD line following with **Edge Assist** for tight curves and a **90° Vault + Wait-for-White** engine for right-angle corners.

---

## State Machine

| State | Behavior |
| :--- | :--- |
| **`IDLE`** | Short-brakes and waits calmly until placed onto a black line (`activeCount > 0`). |
| **`TRACKING`** | Normal driving using PD steering, Edge Assist, and 90° Vault detection. |
| **`TURNING_90`** | Executes a locked spin (`SPIN_SPEED = 145`) until center sensors (`D4` or `D5`) re-acquire the line. |
| **`RECOVERING`** | Blind recovery spin when `TANK_SPIN_ON_LINE_LOSS = true` (off by default in V1). |
| **`HOLD_STOP`** | Optional post-90° inspection freeze; automatically re-arms after lifting off the line for `400 ms`. |

---

## How Turning Works

1. **PD Line Tracking (Smooth Curves):**
   * Error comes from active `D1..D8` weights (`-100..+100` typical).
   * `correction = Kp * error + Kd * (error - lastError)` with `Kp = 2.0`, `Kd = 14.0`.
   * Wheel commands: `left = BASE_SPEED - correction`, `right = BASE_SPEED + correction` (`BASE_SPEED = 130`).

2. **Edge Assist (Outer Sensors `D7/D8` or `D1/D2`):**
   * If `D4`/`D5` lose the line and `|error| >= EDGE_ASSIST_ERROR_MIN` (`40`), the inner wheel actively reverses (`-180`) while the outer wheel pushes (`+220`).
   * This gives fast, symmetric cornering in both directions even before a 90° trigger occurs.

3. **90° Vault + Wait-for-White (Right-Angle Corners):**
   * **Latch:** If `>= 3` sensors trigger on one side (`TURN_SENSOR_THRESHOLD = 3`, Left checked first), `_lockedTurn` latches and beeps (`50 ms`).
   * **Intersection Blindness:** While latched, `pdError` forces to `0` so the bot rolls straight across the bar instead of wobbling early.
   * **Wait-for-White:** Once all 8 sensors leave the bar (`activeCount == 0`), it enters `TURNING_90` and tank-spins at `145` until `D4` or `D5` catches the perpendicular line.
   * **Safety Timeout:** If the turn runs past `LINE_LOSS_TIMEOUT_MS` (`1000 ms`) without finding a line, it short-brakes back to `IDLE`.

---

## Quick Tuning Guide ([RobotConfig.h](../include/RobotConfig.h))

| Constant | Default | Effect |
| :--- | :--- | :--- |
| `BASE_SPEED` | `130` | Straightaway cruise speed (`0..255`). |
| `KP`, `KD` | `2.0f`, `14.0f` | Higher `Kp` = sharper curve bite; higher `Kd` = less oscillation/wobble. |
| `EDGE_INNER_REV_SPEED` | `-180` | Inner wheel reverse bite when center loses the line (`|error| >= 40`). |
| `EDGE_OUTER_FWD_SPEED` | `220` | Outer wheel forward drive during Edge Assist. |
| `SPIN_SPEED` | `145` | In-place spin speed for 90° corners. |
| `USE_TANK_SPIN_FOR_90` | `true` | `true` = spin both wheels opposite; `false` = single-wheel pivot (`PIVOT_OUTER_SPEED`). |
| `STOP_AFTER_90_TURN_MS` | `0` | Set `> 0` (e.g. `1000`) to halt into `HOLD_STOP` after a 90° turn for debugging. |
| `TANK_SPIN_ON_LINE_LOSS` | `false` | `false` = brake on white gap; `true` = spin in place to search for lost line. |
