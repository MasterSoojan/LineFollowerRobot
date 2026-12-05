# ESP32 Autonomous Line Follower Robot

Dual-core OOP firmware for an ESP32-based autonomous line follower robot, built with PlatformIO and the Arduino/ESP-IDF framework.

**Current Code Status:** **V1 — Verified Curves & 90° Corners Runner** (saved at `prototype/v1-stable` / `v1.0-prototype`).  
Reliable on smooth loops (Track 1) and consecutive 90° corners in both directions (Track 2). See **[Code Status & Capabilities](docs/code-status.md)** for full details on what it handles and what is planned next.

---

## Documentation

| Guide | Summary |
| :--- | :--- |
| **[Docs Home](docs/README.md)** | Index of all human-readable documentation |
| **[Code Status & Capabilities](docs/code-status.md)** | What the code can handle right now, configurable flags, and V2 targets |
| **[Architecture](docs/architecture.md)** | Core 1 (1 kHz control) vs Core 0 (Wi-Fi/OTA/telemetry) layout |
| **[Sensors](docs/sensors.md)** | SmartElex RLS-08 8-IR array pins, 5V power note, and error weights |
| **[Motors](docs/motors.md)** | TB6612FNG pins, 20 kHz MCPWM, calibration, and emergency braking |
| **[Navigation & Tuning](docs/navigation.md)** | PD tracking, Edge Assist, 90° Vault turns, and tuning constants |
| **[Setup & Workflow](docs/workflow.md)** | Wi-Fi secrets, OTA IP config, auto-upload fallback, and live dashboard |

*(AI / deep engineering hardware notes live separately in [docs/brain.md](docs/brain.md).)*

---

## Quick Start

1. Copy [include/Secrets.h.example](include/Secrets.h.example) to `include/Secrets.h` (git-ignored) and set your hotspot SSID, password, static IP, and OTA password.
2. Optionally create `platformio_override.ini` (git-ignored) with `custom_ota_ip`, `custom_ota_host`, and `custom_ota_auth`.
3. Click **Upload** in PlatformIO — `scripts/auto_upload.py` flashes wirelessly over Wi-Fi if the bot is reachable, or falls back to USB automatically.
4. Open `http://<robot-ip>/` on your browser for the live sensor, PD, and motor PWM dashboard.
