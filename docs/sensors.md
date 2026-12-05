# Sensors (SmartElex RLS-08)

The robot reads a 2–3 cm black line on a white floor using an 8-channel **SmartElex RLS-08** digital IR array.

---

## Pinout & Polarity

Sensors are indexed **Right (`D1`) $\rightarrow$ Left (`D8`)**:

| Sensor | Position | ESP32 GPIO | Error Weight |
| :--- | :--- | :--- | :--- |
| `D1` | Far Right | `GPIO 36` (VP) | `-100` |
| `D2` | Outer Right | `GPIO 39` (VN) | `-70` |
| `D3` | Inner Right | `GPIO 34` | `-45` |
| `D4` | Center Right | `GPIO 35` | `-15` |
| `D5` | Center Left | `GPIO 32` | `+15` |
| `D6` | Inner Left | `GPIO 33` | `+45` |
| `D7` | Outer Left | `GPIO 21` | `+70` |
| `D8` | Far Left | `GPIO 19` | `+100` |

* **Logic Polarity:** `HIGH` (`1`) = black line detected, `LOW` (`0`) = white floor.
* **Sign Convention:** Negative error means the line is to the **right**; positive error means the line is to the **left**.
* **Center Detection (`centerActive`):** `true` whenever `D4` or `D5` sees black.

---

## Important Hardware Power Note

* **Power the RLS-08 from 5V (`LM2596 OUT+`), NOT ESP32 `3V3`.**
* Its LM324 comparator output drops ~1.3–1.5V below VCC. At `3.3V` supply, HIGH outputs sit near `~1.95V` — unreliable for ESP32 GPIOs (especially `D7/D8` on `GPIO 21/19`, which showed stuck `0` until moved to 5V).
* At `5.0V` supply, LM324 HIGH sits cleanly around `~3.3V–3.5V` with safe logic margins across all 8 channels.

---

## What `SensorArray::read()` Outputs

Every `1 ms`, `SensorArray::read()` builds a `SensorReading` struct containing:
* `mask` — 8-bit bitmap of active sensors (`bit 0 = D1` .. `bit 7 = D8`)
* `activeCount` — total sensors on black (`0..8`)
* `rightActive` / `leftActive` — active count per half (`D1..D4` vs `D5..D8`)
* `centerActive` — whether `D4` or `D5` sees the line
* `error` — sum of active weights (`0` when centered across `D4+D5`)
