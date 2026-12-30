"""Assemble the public release from a complete, matched board build matrix."""
import argparse
import hashlib
import re
import shutil
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

BOARDS = (
    "PI_PICO", "PI_PICO2", "PI_PICOW", "PI_PICO2W", "RP2040_ZERO",
    "RP2350_ZERO", "RP2350_USB_A", "RP2040_XIAO", "RP2354", "OGX_LIVE",
    "ADAFRUIT_FEATHER", "EXTERNAL_4CH_I2C", "ESP32_BLUEPAD32_I2C",
    "DYNAMIGHT_DVD_DONGLE", "ESP32_BLUERETRO_I2C",
)
HYBRIDS = {"DYNAMIGHT_DVD_DONGLE", "ESP32_BLUEPAD32_I2C"}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def nonempty(path):
    require(path.is_file() and path.stat().st_size > 0, f"Missing or empty artifact: {path}")
    return path


def exactly_one(root, pattern):
    found = list(root.rglob(pattern))
    require(len(found) == 1, f"Expected exactly one {pattern} under {root}, got {len(found)}")
    return nonempty(found[0])


def write_checksums(root):
    files = sorted(p for p in root.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
    (root / "SHA256SUMS.txt").write_text(
        "".join(f"{sha256(p)}  {p.relative_to(root).as_posix()}\n" for p in files),
        encoding="utf-8",
    )


def package(artifacts, output, version, revision, guide):
    require(re.fullmatch(r"v[0-9A-Za-z.-]+", version), "Invalid firmware version")
    require(re.fullmatch(r"[0-9a-f]{7}", revision), "Invalid short commit")
    require(not output.exists() or not any(output.iterdir()), "Release directory must be empty")
    nonempty(guide)
    # Only accept the current run's named board artifacts; don't pick the first
    # plausible UF2 from a shared folder or mix files from separate commits.
    expected_dirs = {f"uf2-{board}-{revision}" for board in BOARDS}
    expected_dirs |= {f"hybrid-{board}-{revision}" for board in HYBRIDS}
    actual_dirs = {p.name for p in artifacts.iterdir() if p.is_dir() and p.name.startswith(("uf2-", "hybrid-"))}
    require(actual_dirs == expected_dirs,
            f"Artifact matrix mismatch: missing {sorted(expected_dirs - actual_dirs)}, extra {sorted(actual_dirs - expected_dirs)}")

    public = []
    recovery = {}
    licenses = []
    for board in BOARDS:
        root = artifacts / f"uf2-{board}-{revision}"
        prefix = f"OGX-Mini-{version}-{board}-"
        uf2s = sorted(root.rglob("*.uf2"))
        require(all(p.name.startswith(prefix) and p.name.endswith(f"-{revision}.uf2") for p in uf2s),
                f"Wrong board, version or commit in {root}")
        require(len({p.name for p in uf2s}) == len(uf2s), f"Duplicate UF2 in {root}")
        for p in uf2s:
            nonempty(p)
        normal = [p for p in uf2s if "HybridInstaller" not in p.name]
        manual = [p for p in uf2s if p.name.endswith(f"-HybridInstaller-Manual-{revision}.uf2")]
        automatic = [p for p in uf2s if p.name.endswith(f"-AutoHybridInstaller-{revision}.uf2")]
        require(len(normal) == 1, f"Expected one standalone UF2: {board}")
        if board not in HYBRIDS:
            require(len(uf2s) == 1, f"Unexpected installer: {board}")
            public.append(normal[0])
            continue
        require(len(manual) == 1, f"Expected one manual installer: {board}")
        require(len(automatic) == (1 if board == "DYNAMIGHT_DVD_DONGLE" else 0),
                f"Incorrect automatic installer policy: {board}")
        require(len(uf2s) == len(normal) + len(manual) + len(automatic), f"Unexpected UF2: {board}")
        recommended = automatic[0] if automatic else manual[0]
        public.append(recommended)
        hybrid_root = artifacts / f"hybrid-{board}-{revision}"
        image = exactly_one(hybrid_root, f"OGX-Mini-{board}-ESP32-{revision}.combined.bin")
        # The per-board development ZIP remains available in Actions, but does
        # not need to be a separate public attachment.
        exactly_one(hybrid_root, f"OGX-Mini-{board}-HybridPackage-{revision}.zip")
        licenses.append(exactly_one(hybrid_root, "ESP-Serial-Flasher-LICENSE.txt"))
        recovery[board] = [p for p in uf2s if p != recommended] + [image]
    require(len(public) == len(BOARDS) and len({p.name for p in public}) == len(BOARDS),
            "Expected exactly one public UF2 for each board")
    require(all(p.read_bytes() == licenses[0].read_bytes() for p in licenses),
            "Hybrid flasher licence files differ")

    output.mkdir(parents=True, exist_ok=True)
    for p in public:
        shutil.copy2(p, output / p.name)
    # Keep optional recovery files separate and labelled by physical board.
    # No standalone ESP32 BIN, spare UF2 or board ZIP at public release root.
    archive = output / f"OGX-Mini-{version}-Hybrid-Recovery-{revision}.zip"
    with ZipFile(archive, "w", compression=ZIP_DEFLATED, compresslevel=6) as z:
        z.writestr("README.txt",
                   "RECOVERY ONLY — normal installation uses the single board UF2 on the release page.\n"
                   "Use only the folder matching the physical board and the same release commit.\n"
                   "DynaMight: manual installer is an alternative to the public automatic installer.\n"
                   "Generic Bluepad32: the manual installer is the public UF2; standalone parts are here.\n"
                   "Never use these ESP32 images on BlueRetro. Read INSTALLATION.md before writing.\n")
        z.write(guide, "INSTALLATION.md")
        z.write(licenses[0], "ESP-Serial-Flasher-LICENSE.txt")
        for board in sorted(recovery):
            entries = sorted(recovery[board])
            for p in entries:
                z.write(p, f"{board}/{p.name}")
            z.writestr(f"{board}/SHA256SUMS.txt",
                       "".join(f"{sha256(p)}  {p.name}\n" for p in entries))
    write_checksums(output)
    require(len(list(output.glob("*.uf2"))) == 15, "Incorrect public UF2 count")
    require(len(list(output.iterdir())) == 17, "Unexpected public release assets")
    print(f"Packaged {len(public)} recommended UF2s, one recovery ZIP and a checksum manifest.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--artifacts", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--version", required=True)
    parser.add_argument("--revision", required=True)
    parser.add_argument("--guide", required=True, type=Path)
    args = parser.parse_args()
    try:
        package(args.artifacts, args.output, args.version, args.revision, args.guide)
    except (OSError, ValueError) as exc:
        print(f"Release packaging failed: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
