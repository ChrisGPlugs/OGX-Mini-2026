"""Require the final UF2 to contain the exact payload and the intended update policy."""
import argparse
import hashlib
import pathlib
import struct
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("uf2", type=pathlib.Path)
parser.add_argument("elf", type=pathlib.Path)
parser.add_argument("payload_file", type=pathlib.Path)
parser.add_argument("--manual", action="store_true", help="Require a manual installer without an automatic-update marker")
args = parser.parse_args()
uf2, elf, payload_file = args.uf2, args.elf, args.payload_file
payload = payload_file.read_bytes()
nm = subprocess.check_output(["arm-none-eabi-nm", "-n", str(elf)], text=True)
symbols = {}
for line in nm.splitlines():
    fields = line.split()
    if len(fields) == 3 and fields[-1] in {"ogxm_hybrid_marker", "ogxm_hybrid_payload"}:
        symbols[fields[-1]] = int(fields[0], 16)
image = symbols["ogxm_hybrid_payload"]
marker = symbols.get("ogxm_hybrid_marker")
if args.manual:
    assert marker is None, "Manual installer unexpectedly contains an automatic-update marker"
else:
    assert marker is not None, "Automatic-update marker missing from ELF"
    assert marker % 4096 == 0, "Marker not sector-aligned"
    assert marker + 4096 <= image or image + len(payload) <= marker, "Marker overlaps image"

blocks = {}
raw = uf2.read_bytes()
assert len(raw) % 512 == 0
for pos in range(0, len(raw), 512):
    chunk = raw[pos:pos + 512]
    magic0, magic1, flags, address, size, *_ = struct.unpack_from("<8I", chunk)
    assert (magic0, magic1, struct.unpack_from("<I", chunk, 508)[0]) == (0x0A324655, 0x9E5D5157, 0x0AB16F30)
    if flags & 1:  # not main flash
        continue
    assert 0 < size <= 476
    for i, b in enumerate(chunk[32:32 + size]):
        if address + i in blocks:
            assert blocks[address + i] == b
        blocks[address + i] = b
expected = b"OGXMARK1" + hashlib.md5(payload).hexdigest().encode() + b"\xff" * 4056
if not args.manual:
    assert bytes(blocks[marker + i] for i in range(4096)) == expected, "Fresh marker missing from UF2"
assert bytes(blocks[image + i] for i in range(len(payload))) == payload, "UF2 payload differs from ESP32 BIN"
policy = "manual confirmation (no marker)" if args.manual else f"automatic marker at 0x{marker:08x}"
print(f"UF2 verified: {policy}; {len(payload)} embedded bytes")
