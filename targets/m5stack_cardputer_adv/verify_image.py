"""Check ESP-IDF's outputs before offering a full flash image at offset 0."""
import hashlib
import json
from pathlib import Path

BUILD = Path(__file__).resolve().parent / "build"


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
    if not {0, 0x8000, 0x10000}.issubset(parts):
        raise ValueError("Unexpected bootloader, partition or application offset")
    end = 0
    for offset, name in sorted(parts.items()):
        block = (build / name).read_bytes()
        if not block or offset < end or data[offset:offset + len(block)] != block:
            raise ValueError(f"Invalid merged segment at {offset:#x} for {name}")
        end = offset + len(block)
    for offset in (0, 0x10000):
        # ESP image magic followed by chip ID 9 (ESP32-S3) at header byte 12.
        if data[offset] != 0xE9 or data[offset+12:offset+14] != b"\x09\x00":
            raise ValueError(f"Invalid ESP32-S3 image header at {offset:#x}")
    out = build / "Cardputer-ADV-UI.bin"
    out.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()
    (build / "SHA256SUMS").write_text(f"{digest}  {out.name}\n", encoding="ascii")
    print(f"{out}  {len(data)} bytes  SHA-256 {digest}")


if __name__ == "__main__":
    verify(BUILD)
