# Setup, OTA & Telemetry Workflow

All Wi-Fi credentials and local IP overrides stay strictly **git-ignored** so secrets are never pushed to GitHub.

---

## 1. Wi-Fi & Hotspot Credentials (`include/Secrets.h`)

Copy [Secrets.h.example](../include/Secrets.h.example) to `include/Secrets.h` and fill in your values:
* `SECRET_WIFI_SSID` / `SECRET_WIFI_PASSWORD` — your phone/laptop hotspot
* `SECRET_STATIC_IP` / `SECRET_GATEWAY` / `SECRET_SUBNET` — optional static IP (e.g. `192.168.137.5` for Windows Mobile Hotspot)
* `SECRET_OTA_PASSWORD` — OTA upload password

**Changing the Hotspot IP:**  
Update `SECRET_STATIC_IP` in `include/Secrets.h` **and** `custom_ota_ip` in `platformio_override.ini` so the robot and upload script match.

---

## 2. Smart Auto-Upload (`scripts/auto_upload.py`)

Create a local `platformio_override.ini` (git-ignored):

```ini
[env:esp32doit-devkit-v1]
custom_ota_ip = 192.168.137.5
custom_ota_host = line-follower-robot.local
custom_ota_auth = YOUR_OTA_PASSWORD
```

When you click **Upload** in PlatformIO:
1. [auto_upload.py](../scripts/auto_upload.py) probes `custom_ota_ip` / `custom_ota_host` for ~2 seconds.
2. **Robot online on Wi-Fi:** switches automatically to wireless `espota` flashing (`emergencyStop()` brakes wheels first).
3. **Robot offline:** falls back automatically to wired USB flashing (`esptool` at `921600` baud).

---

## 3. Live Browser Dashboard & Serial Telemetry

Once connected to Wi-Fi, open **`http://<robot-ip>/`** (or `http://line-follower-robot.local/`) in any phone or laptop browser:
* Live 8-sensor bar (`D1` Right $\rightarrow$ `D8` Left)
* Active navigation state (`IDLE`, `TRACKING`, `TURNING_90`, `RECOVERING`, `HOLD_STOP`)
* Signed `error`, `pdCorrection`, Left/Right motor PWM, and Core 1 loop frequency (`Hz`)

USB Serial also streams Teleplot-formatted values (`115200` baud, `~33 Hz`) for VS Code Teleplot graphing.

---

## 4. Repository Branches

| Branch / Tag | Purpose |
| :--- | :--- |
| **`main`** | Active clean OOP firmware |
| **`prototype/v1-stable`** / **`v1.0-prototype`** | Frozen verified V1 Curves & 90° Corners baseline |
| **`archive/vibecoded-v6.1`** | Legacy prototype baseline (`v6.1-vibecoded`) |
| **`test/sensors`** | Wireless 8-channel IR sensor web monitor |
| **`test/motors`** | Bench polarity & floor drift calibration test |
| **`test/esp32-pins`** | Bare-board ESP32 GPIO continuity tester |
| **`study`** | Beginner-commented Milestone 1 learning edition |
