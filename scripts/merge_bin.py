import os
Import("env")

def merge_bin(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    merged = os.path.join(build_dir, "merged-binary.bin")
    esptool = env.subst("$PYTHONEXE")
    esptool_py = os.path.join(
        env.PioPlatform().get_package_dir("tool-esptoolpy"),
        "esptool.py",
    )
    framework_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32")
    boot_app0 = os.path.join(framework_dir, "tools", "partitions", "boot_app0.bin")

    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    firmware = os.path.join(build_dir, "firmware.bin")

    cmd = [
        f'"{esptool}"',
        f'"{esptool_py}"',
        "--chip", "esp32c3",
        "merge_bin",
        "-o", f'"{merged}"',
        "--flash_mode", "dio",
        "--flash_freq", "80m",
        "--flash_size", "4MB",
        "0x0", f'"{bootloader}"',
        "0x8000", f'"{partitions}"',
        "0xe000", f'"{boot_app0}"',
        "0x10000", f'"{firmware}"',
    ]
    print("=== Merging flash binary for esp-emu ===")
    rc = env.Execute(" ".join(cmd))
    if rc == 0 and os.path.exists(merged):
        size_kb = os.path.getsize(merged) / 1024.0
        print(f"=== merged-binary.bin ready: {merged} ({size_kb:.1f} KB) ===")
    else:
        print(f"=== merge_bin failed (rc={rc}) ===")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_bin)
