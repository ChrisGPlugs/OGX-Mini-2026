"""Require the final UF2 to contain the exact payload and a fresh marker."""
import hashlib
import pathlib
import struct
import subprocess
import sys

uf2, elf, payload_file = map(pathlib.Path, sys.argv[1:])
payload = payload_file.read_bytes()
nm = subprocess.check_output(["arm-none-eabi-nm", "-n", str(elf)], text=True)
symbols = {}
for line in nm.splitlines():
    fields = line.split()
    if len(fields) == 3 and fields[-1] in {"ogxm_hybrid_marker", "ogxm_hybrid_payload"}:
        symbols[fields[-1]] = int(fields[0], 16)
marker = symbols["ogxm_hybrid_marker"]
image = symbols["ogxm_hybrid_payload"]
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
assert bytes(blocks[marker + i] for i in range(4096)) == expected, "Fresh marker missing from UF2"
assert bytes(blocks[image + i] for i in range(len(payload))) == payload, "UF2 payload differs from ESP32 BIN"
print(f"UF2 verified: marker at 0x{marker:08x}; {len(payload)} embedded bytes")
