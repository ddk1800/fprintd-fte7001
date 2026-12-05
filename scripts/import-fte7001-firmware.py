#!/usr/bin/env python3
"""Generate the local FT9338 firmware include from an authorized raw blob."""

import argparse
import hashlib
from pathlib import Path
import sys

EXPECTED_SIZE = 14136
EXPECTED_SHA256 = "3bd69cf5690378756ac9bea5e8021a5c1fa152c12c752b97f98e34dbf9ac7637"
DEFAULT_OUTPUT = Path(__file__).resolve().parents[1] / "libfprint/drivers/ft9338-firmware.inc"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware", type=Path, help="authorized raw 14,136-byte FT9338 firmware payload")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--force", action="store_true", help="replace an existing generated include")
    args = parser.parse_args()

    payload = args.firmware.read_bytes()
    digest = hashlib.sha256(payload).hexdigest()
    if len(payload) != EXPECTED_SIZE:
        parser.error(f"expected {EXPECTED_SIZE} bytes, got {len(payload)}")
    if digest != EXPECTED_SHA256:
        parser.error(f"firmware SHA-256 mismatch: got {digest}; refusing unknown image")
    if args.output.exists() and not args.force:
        parser.error(f"refusing to overwrite {args.output}; pass --force to replace it")

    lines = [
        "// Locally generated proprietary FT9338 firmware include.",
        "// Do not redistribute; see docs/firmware.md.",
        f"// SHA-256: {digest}",
        f"static const guint8 ft9338_firmware_blob[{EXPECTED_SIZE}] = {{",
    ]
    for i in range(0, len(payload), 12):
        lines.append("  " + ", ".join(f"0x{byte:02x}" for byte in payload[i : i + 12]) + ",")
    lines.append("};")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(lines) + "\n", encoding="ascii")
    print(f"Wrote {args.output} ({len(payload)} bytes; SHA-256 {digest})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
