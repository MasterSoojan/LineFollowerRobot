"""
auto_upload.py - PlatformIO pre-build hook for automatic Wi-Fi OTA -> USB fallback.
Runs ONLY during upload targets; regular builds incur zero delay.
"""

Import("env")
import subprocess
import sys

def is_host_reachable(host: str, timeout_ms: int = 1800) -> bool:
    if not host:
        return False
    cmd = ["ping", "-n", "1", "-w", str(timeout_ms), host]
    try:
        res = subprocess.run(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=(timeout_ms / 1000.0) + 0.5,
        )
        return res.returncode == 0 and "TTL=" in res.stdout.upper()
    except Exception:
        return False

if "upload" in COMMAND_LINE_TARGETS:
    ota_ip = env.GetProjectOption("custom_ota_ip", "").strip()
    ota_auth = env.GetProjectOption("custom_ota_auth", "").strip()

    if ota_ip:
        print(f"[AutoUpload] Checking Wi-Fi OTA target {ota_ip} (2s timeout)...")
        if is_host_reachable(ota_ip, timeout_ms=1800):
            print(f"[AutoUpload] {ota_ip} is ONLINE -> Using wireless espota!")
            env.Replace(UPLOAD_PROTOCOL="espota", UPLOAD_PORT=ota_ip)
            if ota_auth:
                env.Replace(UPLOAD_FLAGS=[f"--auth={ota_auth}"])
        else:
            print(f"[AutoUpload] {ota_ip} unreachable -> Falling back to USB wire (esptool)!")
            env.Replace(UPLOAD_PROTOCOL="esptool", UPLOAD_PORT="")
            if "UPLOAD_FLAGS" in env:
                del env["UPLOAD_FLAGS"]
    else:
        print("[AutoUpload] No custom_ota_ip set -> Using USB wire (esptool).")
