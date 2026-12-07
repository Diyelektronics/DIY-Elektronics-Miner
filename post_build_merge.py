
#!/usr/bin/env python3
"""
DIY Elektronics Miner firmware merging script.

Based on the original NerdMiner_v2 post-build script,
ported from merge_firmware_universal.js.

Initial release target: ESP32-2432S028R.
"""

import re
import shutil
import hashlib
from pathlib import Path

Import("env")


def get_firmware_version(project_dir):
    version_file = project_dir / "src" / "version.h"

    content = version_file.read_text(encoding="utf-8")

    match = re.search(
        r'#define\s+CURRENT_VERSION\s+"([^"]+)"',
        content
    )

    if not match:
        raise RuntimeError("CURRENT_VERSION not found")

    version = match.group(1)

    if not re.fullmatch(r"[A-Za-z0-9._-]+", version):
        raise RuntimeError("Invalid firmware version")

    return version


def create_merged_firmware(source, target, env):

    project_dir = Path(env.subst("$PROJECT_DIR"))
    build_dir = Path(env.subst("$BUILD_DIR"))
    env_name = env.subst("$PIOENV")

    if env_name != "ESP32-2432S028R":
        print("Factory generation skipped: unsupported board")
        return

    version = get_firmware_version(project_dir)

    print("\n========================================")
    print("DIY Elektronics Miner")
    print("Version:", version)
    print("Board:", env_name)
    print("========================================")

    framework_dir = env.PioPlatform().get_package_dir(
        "framework-arduinoespressif32"
    )

    if not framework_dir:
        raise RuntimeError("Arduino ESP32 framework not found")

    bootloader_file = build_dir / "bootloader.bin"
    partitions_file = build_dir / "partitions.bin"
    firmware_file = build_dir / "firmware.bin"

    boot_app0_file = (
        Path(framework_dir)
        / "tools"
        / "partitions"
        / "boot_app0.bin"
    )

    files_to_merge = [
        ("bootloader", 0x1000, bootloader_file),
        ("partitions", 0x8000, partitions_file),
        ("boot_app0", 0xE000, boot_app0_file),
        ("firmware", 0x10000, firmware_file),
    ]

    flash_size = 0x400000
    merged_data = bytearray([0xFF] * flash_size)

    max_address = 0

    for index, (name, address, file_path) in enumerate(
        files_to_merge
    ):

        if not file_path.is_file():
            raise RuntimeError(
                f"Required file missing: {file_path}"
            )

        data = file_path.read_bytes()

        if not data:
            raise RuntimeError(
                f"Empty binary file: {file_path}"
            )

        end_address = address + len(data)

        if index + 1 < len(files_to_merge):
            limit = files_to_merge[index + 1][1]
        else:
            limit = flash_size

        if end_address > limit:
            raise RuntimeError(
                f"{name} exceeds its available flash region"
            )

        merged_data[address:end_address] = data

        max_address = max(max_address, end_address)

        print(
            f"{name}: 0x{address:06X} "
            f"({len(data)} bytes)"
        )

    actual_end = (
        (max_address + 4095) // 4096
    ) * 4096

    version_dir = project_dir / "firmware" / version

    version_dir.mkdir(parents=True, exist_ok=True)

    factory_file = (
        version_dir / f"{env_name}_factory.bin"
    )

    update_file = (
        version_dir / f"{env_name}_firmware.bin"
    )

    factory_file.write_bytes(
        merged_data[:actual_end]
    )

    shutil.copy2(firmware_file, update_file)

    checksum_file = version_dir / "SHA256SUMS.txt"

    with checksum_file.open("w", encoding="utf-8") as f:

        for file_path in (factory_file, update_file):

            checksum = hashlib.sha256(
                file_path.read_bytes()
            ).hexdigest()

            f.write(
                f"{checksum}  {file_path.name}\n"
            )

    print("\nFirmware generation successful")
    print("Factory:", factory_file)
    print("Update:", update_file)
    print("Checksums:", checksum_file)
    print("========================================")


env.AddPostAction(
    "$BUILD_DIR/firmware.bin",
    create_merged_firmware
)
