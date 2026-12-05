# Documentation

Human-friendly guides for the ESP32 Line Follower Robot firmware.

* **Current Code Status:** **V1 — Verified Curves & 90° Corners Runner** (saved on `prototype/v1-stable` / `v1.0-prototype`)

## Guides

| Document | What's Inside |
| :--- | :--- |
| [Code Status & Capabilities](code-status.md) | What the bot can handle right now, configurable modes, and known limits |
| [Architecture](architecture.md) | Dual-core task split, module responsibilities, and file layout |
| [Sensors](sensors.md) | SmartElex RLS-08 wiring, 5V power requirement, and line-error math |
| [Motors](motors.md) | TB6612FNG pins, 20 kHz silent PWM, calibration, and emergency braking |
| [Navigation & Tuning](navigation.md) | How PD tracking, Edge Assist, and 90° turns work + tuning cheatsheet |
| [Setup & Workflow](workflow.md) | Hotspot IP/Wi-Fi setup, wireless OTA uploads, live dashboard, and branches |

> **Note:** [brain.md](brain.md) is the detailed engineering log and AI context file covering full hardware history and power-rail debugging.
