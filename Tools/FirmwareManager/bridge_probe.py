#!/usr/bin/env python3
"""Phase 1: read-only ESP32 probe/backup through the OGX-Mini USB UART bridge."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="Explicit Linux serial device, e.g. /dev/ttyACM0")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--wait", type=float, default=0,
                        help="Seconds to wait for the serial device to appear (start unplugged)")
    parser.add_argument("--backup", type=Path, help="Read ALL flash into a new file (no overwrite)")
    parser.add_argument("--auto-reset", action="store_true",
                        help="Try esptool's DTR/RTS reset instead of manual MODESEL entry")
    args = parser.parse_args()
    if args.baud <= 0 or args.wait < 0:
        parser.error("baud must be positive and wait must be non-negative")
    dest = args.backup
    if dest is not None and (dest.exists() or dest.is_symlink()):
        parser.error("backup already exists; choose a new filename")
    if dest is not None and not dest.parent.is_dir():
        parser.error("backup directory does not exist")

    cmd = [sys.executable, "-m", "esptool", "--chip", "esp32",
           "--port", args.port, "--baud", str(args.baud),
           "--before", "default-reset" if args.auto_reset else "no-reset",
           "--after", "no-reset"]
    deadline = time.monotonic() + args.wait
    if not Path(args.port).exists() and args.wait:
        print(f"Waiting for {args.port}; hold MODESEL and connect USB.", flush=True)
    while not Path(args.port).exists():
        if time.monotonic() >= deadline:
            print(f"Serial device not found: {args.port}", file=sys.stderr)
            return 1
        time.sleep(0.05)
    try:
        if dest is None:
            subprocess.run(cmd + ["flash-id"], check=True)
            print("Probe passed. Power-cycle with MODESEL released to exit bridge.")
            return 0
        # Never replace a pre-existing backup, even if another process creates it
        # while the read is in progress. Keep partial images out of the final path.
        with tempfile.TemporaryDirectory(prefix=".esp32-backup-", dir=dest.parent) as temp:
            partial = Path(temp) / "flash.bin"
            subprocess.run(cmd + ["read-flash", "0", "ALL", str(partial)], check=True)
            size = partial.stat().st_size
            if not size or size % 4096:
                raise ValueError(f"Unexpected flash image size: {size}")
            sha = hashlib.sha256()
            with partial.open("rb") as image:
                for chunk in iter(lambda: image.read(1024 * 1024), b""):
                    sha.update(chunk)
            os.chmod(partial, 0o600)
            os.link(partial, dest)
            print(f"Backup saved: {dest} ({size} bytes)")
            print(f"SHA-256: {sha.hexdigest()}")
        print("Power-cycle with MODESEL released to exit bridge.")
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"Operation failed: {error}", file=sys.stderr)
        print("No flash write or erase command was issued. Power-cycle and retry.", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
