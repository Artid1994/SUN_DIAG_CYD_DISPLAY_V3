Import("env")
import os
import subprocess

OTA_1_OFFSET = "0x200000"


def after_upload(source, target, env):
    bin_path = env.subst("$BUILD_DIR/firmware.bin")
    if not os.path.isfile(bin_path):
        raise Exception(f"[ota1] missing firmware binary: {bin_path}")

    port = env.get("UPLOAD_PORT") or "/dev/ttyUSB0"
    cmd = [
        "pio", "pkg", "exec", "-p", "tool-esptool", "--",
        "esptool", "--chip", "esp32", "-p", port, "-b", "460800",
        "write_flash", "--flash_mode", "dout", "--flash_freq", "40m",
        "--flash_size", "4MB", OTA_1_OFFSET, bin_path,
    ]
    print(f"[ota1] writing {bin_path} -> {OTA_1_OFFSET} on {port}")
    subprocess.run(cmd, check=True)
    print("[ota1] ota_1 written; ota_0/ota_1 now identical")


env.AddPostAction("upload", after_upload)