# DynaMight embedded installer

The same UF2 contains normal OGX-Mini RP2040 firmware and the matching
ESP32 combined binary. DynaMight's public download is one automatic installer UF2. The optional Hybrid-Recovery ZIP contains a manual recovery installer, standalone UF2 and ESP32 BIN. See [Hybrid packages](../cmake/HYBRID_PACKAGES.md). The workflow explicitly enables `OGXM_HYBRID_AUTOMATIC_UPDATE` only for the DynaMight automatic variant (OFF by default for normal builds).
On first boot after loading the UF2, if MODESEL is released, it enters
installer mode automatically, verifies the ESP32 image and writes only if
different. On verified success it records completion in an isolated
UF2-owned flash sector and reboots normally. Subsequent normal boots do not
enter the ESP32 bootloader. Failure holds in CDC status until power-cycled;
a short MODESEL press at boot bypasses the automatic updater for recovery.
The later Xbox 1708/1914 Bluetooth fixes were tested on DynaMight. The generic Bluepad32 installer remains manual-only pending hardware qualification.

## Boot choices

- MODESEL released: automatic update if the installed UF2 marker is pending;
  normal adapter once verified. Non-auto builds always run normally.
- Hold MODESEL briefly on power-up, release **before 3 seconds**:
  existing manual USB/UART bridge, usable for recovery with esptool.
- Hold MODESEL for at least **3 seconds** on power-up: installer mode.
  Release the button, then press and hold again for one second to confirm.
  No erase/write in manual mode until this second deliberate press. Release
  MODESEL after confirmation. After a verified match/write, the RP2040
  reports PASS and automatically reboots after three seconds of continuous
  MODESEL release, restoring the saved output mode. A failure remains in CDC.

The installer presents a USB CDC serial port for repeated text status,
which you can monitor with a serial terminal. DTR/RTS and host line
coding are ignored during installer mode. Open the serial port before the
confirmation press if desired. Do not remove power during programming.

The V2.2 WS2812B and suggested V2.1 retrofit are wired to **ESP32 GPIO4**:
the ROM/stub cannot render updater colours. A retained pixel colour is not
proof of progress or success. The serial status is authoritative; after
successful verification and automatic reboot the ESP32 resumes
NeoPixel control. If a future revision has an independently RP-controlled
pixel, the installer can expose progress colours (amber waiting, blue
writing, green pass, red failure) without relying on the target MCU.

## Safeguards

- Supported board only. Automatic updates enabled explicitly for the DynaMight automatic UF2;
  manual mode requires a second confirmation. A verified UF2 completion marker
  is separate from user settings; the workflow checks the actual UF2 contains
  the full image and a fresh marker. No flash-sector erase is used to mark success.
- Embedded combined BIN gets build-time size/format checks and runtime CRC.
- Verify exact ESP32 chip type and 4 MiB flash before modifying any sectors.
- If target image already matches the embedded MD5, skip writes.
- Connect at 115200, negotiate 460800 on the ESP32 stub and RP2040 UART,
  validate flash capacity and pre-write MD5 communication. On failure reset
  and reconnect at 115200 before erasing. After erase begins, any error holds
  in CDC for recovery rather than automatically retrying. Write the image at
  offset zero, verify the full image MD5, report baud and elapsed time, then
  reboot after MODESEL release.
- The RP2040 flash link boundary must remain below the reserved 48 KiB
  settings area. No changes to the settings format.
- On failure, hold in installer mode with a diagnostic error. No automatic
  retry or normal boot. RP2040 BOOTSEL and short MODESEL bridge remain
  available for recovery. Preserve the verified original ESP32 dump.
- Updating the ESP32 image may replace ESP32 settings or pairing data.

Dependency: [Espressif ESP Serial Flasher v1.9.0](https://github.com/espressif/esp-serial-flasher/tree/v1.9.0),
pinned commit 42ec975a920b813437730c4b968372e3391cf046, Apache-2.0.
Its license is included with the build artifact.

## Hardware acceptance – automatic installer

1. Install the new hybrid installer UF2 using RP2040 BOOTSEL.
2. Leave MODESEL released; expect automatic USB CDC updater, progress,
   verification and a normal reboot. Open serial monitor if needed.
3. Connect PS5 controller; test normal input and Options + L1 + R1 for
   three seconds to enter WebApp, then switch back to a controller mode.
4. Cold boot three times; verify the updater does not run again.
5. Reinstall the same UF2; verify successful reboot and saved controller mode. If the ESP32 region still matches, writes are skipped; runtime settings may change the checksum, so a deliberate reinstall may program again.
6. Short MODESEL entry: manual esptool flash-id succeeds (no write).
7. Long MODESEL entry: CDC requests the second confirmation.
8. Check WebApp build variant reports HybridInstaller-Auto.
9. Preserve the original verified backup. Do not deliberately interrupt an
   update until normal write and manual recovery are validated.
