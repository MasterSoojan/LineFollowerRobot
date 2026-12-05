"""
auto_upload.py - PlatformIO pre-build hook for automatic Wi-Fi OTA -> USB fallback.
Runs ONLY during upload targets; regular builds incur zero delay.
"""

Import("env")
import platform
import subprocess

def is_host_reachable(host: str, timeout_ms: int = 1200) -> bool:
    if not host:
        return False
    is_win = platform.system().lower() == "windows"
    cmd = (["ping", "-n", "1", "-w", str(timeout_ms), host]
           if is_win else
           ["ping", "-c", "1", "-W", str(max(1, timeout_ms // 1000)), host])
    try:
        res = subprocess.run(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=(timeout_ms / 1000.0) + 0.6,
        )
        return res.returncode == 0 and "TTL=" in res.stdout.upper()
    except Exception:
        return False

if "upload" in COMMAND_LINE_TARGETS:
    ota_ip   = env.GetProjectOption("custom_ota_ip", "").strip()
    ota_host = env.GetProjectOption("custom_ota_host", "").strip()
    ota_auth = env.GetProjectOption("custom_ota_auth", "").strip()

    candidates = [c for c in (ota_ip, ota_host) if c]
    selected_target = None

    for target in candidates:
        print(f"[AutoUpload] Probing Wi-Fi OTA target {target}...")
        if is_host_reachable(target, timeout_ms=1200):
            selected_target = target
            break

    if selected_target:
        print(f"[AutoUpload] {selected_target} is ONLINE -> Using wireless espota!")
        env.Replace(UPLOAD_PROTOCOL="espota", UPLOAD_PORT=selected_target)
        if ota_auth:
            env.Replace(UPLOAD_FLAGS=[f"--auth={ota_auth}"])
    else:
        print("[AutoUpload] Wi-Fi target unreachable -> Falling back to USB wire (esptool)!")
        env.Replace(UPLOAD_PROTOCOL="esptool", UPLOAD_PORT="")
        if "UPLOAD_FLAGS" in env:
            del env["UPLOAD_FLAGS"]
