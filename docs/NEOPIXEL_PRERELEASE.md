### ChrisGPlugs NeoPixel fork — v1.1.0-pre.2

Based on MegaCadeDev's v1.0.0.13a lineage, with independent fork versioning.
Thanks to wiredopposite, MegaCadeDev, DynaMight1124, felipearmat and the
dependency projects. See the README for further acknowledgements.

- Configurable NeoPixel status colour and reduced brightness/activity indication;
  settings retained across reboots and compatible reinstalls.
- Versioned, fork-aware settings storage; firmware commit and variant identification.
- Xbox 1708/1914 BLE connection, HID report-map and bonding fixes; targeted DMA/PIO
  teardown fix, controller diagnostics and companion WebApp identity reporting.
- DynaMight RP2040/ESP32 support, ESP32 diagnostics and matched installer package.
- Faster hybrid updater: negotiates 460800 baud, falls back to 115200 before erase if needed, verifies the image and reboots automatically after three seconds of continuous MODESEL release. Development testing on DynaMight reduced programming time from about 70 to 25 seconds; exact duration varies.
- Expanded DynaMight BLE lifecycle/scan telemetry and diagnostic history; no new Bluetooth connection policy.
- Four-tab companion WebApp, positional input checking, battery reporting where available, and timed two-motor rumble tests. All ten WebApp acceptance checks passed on the DynaMight setup.
- Generic Bluepad32 hybrid package is build-tested only; not yet hardware validated.
- DynaMight: recommended automatic installer UF2 updates both processors, verifies the ESP32 image and records completion so normal boots do not reprogram it. Manual recovery installer, standalone UF2 and matching ESP32 BIN also included. Generic Bluepad32 remains manual-only.
- Release assets contain a commit ID and SHA-256 checksums.

### Hardware validation and limitations

Earlier commits passed hardware tests on Pico W, Pico 2 W and DynaMight, including
Xbox 1708/1914 input, pairing, mode switching and gameplay; coverage varies by
board/controller. Broader hardware and controller coverage is not yet complete.
DynaMight idle reconnect and NVIDIA Shield pairing can be intermittent; reset the dongle or re-pair if needed. DynaMight V2.2 and generic hybrid hardware remain unqualified. Battery telemetry is not available for every controller. See the project status report for investigation details.
RP2350-USB-A wired reconnects and Xbox controller mode switching can fail
intermittently; reset the adapter after reconnecting if necessary. Experimental
PIO host recovery changes were not merged. PowerA wired 20d6:2006 is not confirmed
reliable. BlueRetro has no embedded installer; do not use a Bluepad32 payload on it.

### Installation

Select the exact board UF2. For hybrid boards, use only the matched package for the
physical board. For DynaMight flash the AutoHybridInstaller UF2 and leave MODESEL released. Generic Bluepad32 and DynaMight manual recovery installers require two deliberate MODESEL holds. Do not interrupt programming; after verified PASS the RP2040 reboots. Back up the ESP32 before programming; combined images can replace
pairing/settings data. Follow the included INSTALLATION.md and the
[hybrid installer guide](https://github.com/ChrisGPlugs/OGX-Mini-2026/blob/ChrisGPlugs-NeoPixel-PicoW/Firmware/RP2040/docs/Hybrid_Installer_Phase2.md).
The [NeoPixel WebApp](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/) can
export a diagnostic JSON report; review it before sharing publicly.
