#!/usr/bin/env python3
"""Extract the known FT9338 firmware payload from a Windows driver file/tree."""

import argparse
import hashlib
from pathlib import Path
import sys

EXPECTED_SIZE = 14136
EXPECTED_SHA256 = "3bd69cf5690378756ac9bea5e8021a5c1fa152c12c752b97f98e34dbf9ac7637"
PAYLOAD_PREFIX = bytes.fromhex("02 32 b0 02 34 99")
DEFAULT_OUTPUT = Path("ft9338-firmware.bin")


def candidates(source: Path):
    if source.is_file():
        yield source
    elif source.is_dir():
        yield from (path for path in sorted(source.rglob("*")) if path.is_file())
    else:
        raise ValueError(f"source path does not exist: {source}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="driver file or DriverStore directory")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--force", action="store_true", help="replace an existing output file")
    args = parser.parse_args()

    if args.output.exists() and not args.force:
        parser.error(f"refusing to overwrite {args.output}; pass --force to replace it")

    hits = []
    try:
        for path in candidates(args.source):
            try:
                data = path.read_bytes()
            except OSError as error:
                print(f"Skipping unreadable file {path}: {error}", file=sys.stderr)
                continue
            offset = 0
            while True:
                offset = data.find(PAYLOAD_PREFIX, offset)
                if offset < 0:
                    break
                end = offset + EXPECTED_SIZE
                if end <= len(data):
                    payload = data[offset:end]
                    if hashlib.sha256(payload).hexdigest() == EXPECTED_SHA256:
                        hits.append((path, offset, payload))
                offset += 1
    except ValueError as error:
        parser.error(str(error))

    if not hits:
        parser.error("no embedded payload matched the expected size and SHA-256; refusing to extract unknown data")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(hits[0][2])
    for path, offset, _ in hits:
        print(f"Verified match: {path} at offset 0x{offset:x}")
    print(f"Extracted {EXPECTED_SIZE} bytes to {args.output} (SHA-256 {EXPECTED_SHA256})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
