# Hybrid firmware packages

For ordinary public installation, download only the recommended UF2 for your physical board (automatic for DynaMight, manual for generic Bluepad32). It contains the matching ESP32 payload. Public releases also include a single optional Hybrid-Recovery ZIP containing board-specific standalone RP2040 UF2s, combined ESP32 BINs, DynaMight manual installer, flasher licence and SHA-256 checksums. The per-board development ZIPs and individual artifacts remain available in GitHub Actions.

| Target | ESP32 image | Installer policy |
| --- | --- | --- |
| DYNAMIGHT_DVD_DONGLE | DynaMight-specific Bluepad32 build | Automatic public UF2; manual installer in recovery ZIP |
| ESP32_BLUEPAD32_I2C | Generic Bluepad32 build (DynaMight flag OFF) | Manual confirmation only, pending hardware validation |
| ESP32_BLUERETRO_I2C | Separate BlueRetro project | Not supported by the embedded installer |

Use only the package matching the physical board and its pinout. The generic and
DynaMight targets use different UART and I2C pin assignments. The installer checks
the classic ESP32 chip type, 4 MiB flash capacity, embedded CRC and target MD5, but
cannot identify the physical PCB. Do not use the Bluepad32 image on BlueRetro.

## DynaMight automatic installation (recommended)

1. Verify the board and package match. Back up the original ESP32 flash if
   migrating from another firmware; a combined image can replace ESP32
   pairing/settings data.
2. Flash the public DynaMight `AutoHybridInstaller-<commit>.uf2` onto
   the RP2040 in BOOTSEL. Leave MODESEL released.
3. Leave power connected while the installer checks, programs and verifies
   the ESP32. No second file or button confirmation is required. USB CDC
   status is authoritative; a retained NeoPixel colour is not progress.
4. After verified PASS and three seconds of MODESEL release, the adapter
   reboots into its saved output mode. Subsequent normal boots do not update
   the ESP32 again. Reinstalling the same UF2 checks the image and skips writing if it already matches; runtime NVS changes may cause a deliberate reinstall to write again.
5. If it reports FAIL, leave it powered while reading the CDC status.
   The manual installer, standalone UF2/BIN and short MODESEL UART bridge
   remain available for recovery.

## Manual installation (generic Bluepad32 or DynaMight recovery)

1. Back up the ESP32 flash using the existing UART bridge and FirmwareManager
   before using an installer. A combined image can overwrite ESP32 settings
   and bonding data within the programmed region.
2. Flash the board-specific `HybridInstaller-Manual` UF2 (public generic Bluepad32 UF2, or DynaMight variant from the recovery ZIP) onto the RP2040 in BOOTSEL.
   A normal boot with MODESEL released does not program the ESP32.
3. Power off. Hold MODESEL while connecting power and keep it held for at least
   three seconds; release when the installer is armed.
4. Hold MODESEL again for at least one second to confirm programming. Monitor
   the USB CDC status, release MODESEL after confirmation, and do not interrupt power during erase, write or verification.
   The installer negotiates 460800 baud; if the pre-erase link checks fail,
   it reconnects at 115200. The final PASS reports the speed and elapsed time
   for a programmed image.
5. Once PASS is reported, keep MODESEL released. After three seconds of continuous release, the RP2040 automatically reboots into the saved output mode and resets the ESP32. A failed update remains in CDC status for recovery.
6. A subsequent manual invocation skips writing only if the region still matches; runtime settings may change the checksum. The standalone RP2040 UF2 and standalone ESP32 BIN are available
   for independent recovery using the UART bridge.

BlueRetro's RP2040 code uses I2C address 0x50 and 16-byte input packets, unlike
Bluepad32 (address 0x01 and 32-byte input packets). Its ESP32 firmware is a
separate submodule (Firmware/ESP32_Blueretro). A separate compatible image,
validated flash layout and installer activation path are required before adding it.
