# DynaMight embedded installer (experimental)

The same UF2 contains normal OGX-Mini RP2040 firmware and the matching
ESP32 combined binary. Normal firmware does not write the ESP32 at boot.
This test intentionally carries forward the last ESP32 LiveReportMap build
(including its unresolved Xbox 1708 issue) so the updater can be validated
using the known-working PS5 controller.

## Boot choices

- MODESEL released: normal adapter, no ESP32 flash writes.
- Hold MODESEL briefly on power-up, release **before 3 seconds**:
  existing manual USB/UART bridge, usable for recovery with esptool.
- Hold MODESEL for at least **3 seconds** on power-up: installer mode.
  Release the button, then press and hold again for one second to confirm.
  No erase/write until this second deliberate press.

The installer presents a USB CDC serial port for repeated text status,
which you can monitor with a serial terminal. DTR/RTS and host line
coding are ignored during installer mode. Open the serial port before the
confirmation press if desired. Do not remove power during programming.

The V2.2 WS2812B and suggested V2.1 retrofit are wired to **ESP32 GPIO4**:
the ROM/stub cannot render updater colours. A retained pixel colour is not
proof of progress or success. The serial status is authoritative; after
successful verification and a normal power-cycle the ESP32 resumes
NeoPixel control. If a future revision has an independently RP-controlled
pixel, the installer can expose progress colours (amber waiting, blue
writing, green pass, red failure) without relying on the target MCU.

## Safeguards

- Supported board only, explicit confirmation; no automatic writes.
- Embedded combined BIN gets build-time size/format checks and runtime CRC.
- Verify exact ESP32 chip type and 4 MiB flash before modifying any sectors.
- If target image already matches the embedded MD5, skip writes.
- If not, write the image at offset zero at 115200 using Espressif's flasher
  library, verify the full image MD5, then report PASS.
- The RP2040 flash link boundary must remain below the reserved 48 KiB
  settings area. No changes to the settings format.
- On failure, hold in installer mode with a diagnostic error. No automatic
  retry or normal boot. RP2040 BOOTSEL and short MODESEL bridge remain
  available for recovery. Preserve the verified original ESP32 dump.
- Updating the ESP32 image may replace ESP32 settings or pairing data.

Dependency: [Espressif ESP Serial Flasher v1.9.0](https://github.com/espressif/esp-serial-flasher/tree/v1.9.0),
pinned commit 42ec975a920b813437730c4b968372e3391cf046, Apache-2.0.
Its license is included with the build artifact.

## Hardware acceptance

1. Install the hybrid installer UF2 using RP2040 BOOTSEL.
2. Normal boot without MODESEL: PS5 input continues to work.
3. Short MODESEL entry: esptool flash-id succeeds (no write).
4. Long MODESEL entry: no automatic programming; CDC status requests second press.
5. Confirm update with second deliberate press. Since the current ESP32
   may already have this exact build, a matching-image PASS is expected.
6. To test actual writing, use a different known ESP32 companion build and
   repeat; check programming progress and final verification, then normal
   boot and PS5 input. Only use a known matched/compatible image.
7. Repeat: already-matching image is skipped, not rewritten.
8. Confirm normal power cycle, WebApp access and NeoPixel operation if fitted.

Do not intentionally interrupt a write until the normal write and recovery
procedures have both been validated.
