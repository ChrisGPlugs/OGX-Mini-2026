"""Prepare the exact merged ESP32 image for embedding in RP2040 XIP flash."""
import hashlib
import pathlib
import sys
import zlib

out = pathlib.Path(sys.argv[1]).resolve()
image = (out / "payload.bin").read_bytes()
# ESP32 IDF combined image at offset zero: bootloader at 0x1000,
# partition table at 0x8000. Require word alignment for ESP Serial Flasher.
if not (0x10000 < len(image) <= 0x180000 and len(image) % 4 == 0
        and image[0x1000] == 0xE9 and image[0x8000:0x8002] == b"\xaa\x50"):
    sys.exit("Not a supported DynaMight merged ESP32 image")
(out / "hybrid_payload.h").write_text(
    "#pragma once\n"
    f"#define HYBRID_IMAGE_SIZE {len(image)}u\n"
    f"#define HYBRID_IMAGE_CRC32 0x{zlib.crc32(image):08x}u\n"
    f'#define HYBRID_IMAGE_MD5 "{hashlib.md5(image).hexdigest()}"\n'
)
# Avoid huge generated C arrays; keep payload in read-only flash, not RAM.
path = (out / "payload.bin").as_posix().replace('"', '\\"')
(out / "payload.S").write_text(
    '.section .rodata.ogxm_hybrid_payload,"a",%progbits\n'
    '.balign 4\n.global ogxm_hybrid_payload\nogxm_hybrid_payload:\n'
    f'.incbin "{path}"\n'
    '#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)\n'
    '.section .rodata.ogxm_hybrid_marker,"a",%progbits\n'
    '.balign 4096\n.global ogxm_hybrid_marker\nogxm_hybrid_marker:\n'
    '.ascii "OGXMARK1"\n'
    f'.ascii "{hashlib.md5(image).hexdigest()}"\n'
    '.fill 4056,1,0xff\n'
    '#endif\n'
)
print(f"Embedded ESP32 payload: {len(image)} bytes; SHA-256 {hashlib.sha256(image).hexdigest()}")
