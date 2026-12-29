### ChrisGPlugs NeoPixel fork — first 1.1 prerelease

Based on MegaCadeDev's v1.0.0.13a lineage, with independent fork versioning.
Thanks to wiredopposite, MegaCadeDev, DynaMight1124, felipearmat and the
dependency projects. See the README for further acknowledgements.

- Configurable NeoPixel status colour and reduced brightness/activity indication;
  settings retained across reboots and compatible reinstalls.
- Versioned, fork-aware settings storage; firmware commit and variant identification.
- Xbox 1708/1914 BLE connection, HID report-map and bonding fixes; targeted DMA/PIO
  teardown fix, controller diagnostics and companion WebApp identity reporting.
- DynaMight RP2040/ESP32 support, ESP32 diagnostics and matched installer package.
- Generic Bluepad32 hybrid package builds successfully; not yet hardware validated.
- Public hybrid installers require deliberate MODESEL confirmation; standalone UF2
  and matching ESP32 BIN are available in each ZIP for independent recovery.
- Release assets contain a commit ID and SHA-256 checksums.

### Hardware validation and limitations

Earlier commits passed hardware tests on Pico W, Pico 2 W and DynaMight, including
Xbox 1708/1914 input, pairing, mode switching and gameplay; coverage varies by
board/controller. The exact new prerelease and other targets still need validation.
RP2350-USB-A wired reconnects and Xbox controller mode switching can fail
intermittently; reset the adapter after reconnecting if necessary. Experimental
PIO host recovery changes were not merged. PowerA wired 20d6:2006 is not confirmed
reliable. BlueRetro has no embedded installer; do not use a Bluepad32 payload on it.

### Installation

Select the exact board UF2. For hybrid boards, use only the matched package for the
physical board. Back up the ESP32 before programming; combined images can replace
pairing/settings data. Follow the included INSTALLATION.md and the
[hybrid installer guide](https://github.com/ChrisGPlugs/OGX-Mini-2026/blob/ChrisGPlugs-NeoPixel-PicoW/Firmware/RP2040/docs/Hybrid_Installer_Phase2.md).
The [NeoPixel WebApp](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/) can
export a diagnostic JSON report; review it before sharing publicly.
