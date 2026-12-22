"""Validate the two ESP-IDF images and export separate USB and Launcher files."""
import hashlib
import json
from pathlib import Path
from struct import unpack_from

BUILD = Path(__file__).resolve().parent / "build"


def check_image(data):
    """ESP-IDF 5.4.1 ESP32-S3 header, segments, XOR checksum and SHA-256 trailer."""
    if len(data) < 24 or data[0] != 0xE9 or data[12:14] != b"\x09\x00":
        raise ValueError("Invalid ESP32-S3 image header")
    if not 1 <= data[1] <= 16 or data[23] != 1:
        raise ValueError("Missing image segments or SHA-256 trailer")
    cursor = 24
    checksum = 0xEF
    for _ in range(data[1]):
        if cursor + 8 > len(data):
            raise ValueError("Truncated segment header")
        address, size = unpack_from("<II", data, cursor)
        cursor += 8
        if size > len(data) - cursor:
            raise ValueError(f"Truncated segment for {address:#x}")
        for byte in data[cursor:cursor + size]:
            checksum ^= byte
        cursor += size
    end = (cursor + 16) & ~15
    if len(data) != end + 32 or data[end - 1] != checksum:
        raise ValueError("Invalid image length or checksum")
    if hashlib.sha256(data[:end]).digest() != data[end:]:
        raise ValueError("Image SHA-256 mismatch")


def verify(build):
    args = json.loads((build / "flasher_args.json").read_text(encoding="utf-8"))
    if args["extra_esptool_args"]["chip"] != "esp32s3":
        raise ValueError("Expected ESP32-S3")
    if args["flash_settings"]["flash_size"] != "8MB":
        raise ValueError("Expected 8 MB flash")

    data = (build / "merged-binary.bin").read_bytes()
    if not 0 < len(data) <= 8 * 1024**2:
        raise ValueError("Invalid image length")
    parts = {int(k, 0): v for k, v in args["flash_files"].items()}
    if set(parts) != {0, 0x8000, 0x10000}:
        raise ValueError("Unexpected flash layout")
    end = 0
    for offset, name in sorted(parts.items()):
        block = (build / name).read_bytes()
        if not block or offset < end or data[offset:offset + len(block)] != block:
            raise ValueError(f"Invalid merged segment at {offset:#x} for {name}")
        end = offset + len(block)
    bootloader = (build / parts[0]).read_bytes()
    app = (build / parts[0x10000]).read_bytes()
    check_image(bootloader)
    check_image(app)
    if bootloader[3] >> 4 != 3 or len(app) > 0x600000:
        raise ValueError("Unexpected flash size or oversized application")
    # First two data partitions are NVS and PHY. Entry three must be factory.
    if unpack_from("<HBBII", data, 0x8000 + 64) != (0x50AA, 0, 0, 0x10000, 0x600000):
        raise ValueError("Unexpected factory partition")

    checksums = []
    for name, image in (("Cardputer-ADV-R3-USB.bin", data), ("Cardputer-ADV-R3-App.bin", app)):
        (build / name).write_bytes(image)
        digest = hashlib.sha256(image).hexdigest()
        checksums.append(f"{digest}  {name}\n")
        print(f"{name}  {len(image)} bytes  SHA-256 {digest}")
    (build / "SHA256SUMS").write_text("".join(checksums), encoding="ascii")


if __name__ == "__main__":
    verify(BUILD)
