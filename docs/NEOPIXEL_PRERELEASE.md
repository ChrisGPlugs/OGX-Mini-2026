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
- DynaMight: recommended automatic installer UF2 updates both processors, verifies the ESP32 image and records completion so normal boots do not reprogram it. The RP2040 now owns the selected mode; firmware reinstall, mode switching, settings persistence and rumble passed on the DynaMight test setup (`a42e10d`). Generic Bluepad32 remains manual-only.
- One recommended UF2 per board, with commit ID and SHA-256 checksums. Optional `Hybrid-Recovery` ZIP contains the extra standalone firmware, matching ESP32 BINs, DynaMight manual installer, recovery instructions and Espressif ESP Serial Flasher licence. Not needed for ordinary installation.

### Hardware validation and limitations

Earlier commits passed hardware tests on Pico W, Pico 2 W and DynaMight, including
Xbox 1708/1914 input, pairing, mode switching and gameplay; coverage varies by
board/controller. Broader hardware and controller coverage is not yet complete.
DynaMight idle reconnect and NVIDIA Shield pairing can be intermittent; reset the dongle or re-pair if needed. DynaMight V2.2 and generic hybrid hardware remain unqualified. Battery telemetry is not available for every controller. See the project status report for investigation details.
DynaMight normal power cycles do not rewrite ESP32 flash. Deliberately reinstalling the same UF2 may rewrite the ESP32 because its runtime settings can change the region checksum; this is not a release blocker.
RP2350-USB-A wired reconnects and Xbox controller mode switching can fail
intermittently; reset the adapter after reconnecting if necessary. Experimental
PIO host recovery changes were not merged. PowerA wired 20d6:2006 is not confirmed
reliable. BlueRetro has no embedded installer; do not use a Bluepad32 payload on it.

### Installation

Select and download only the UF2 matching the physical board. For DynaMight flash the AutoHybridInstaller UF2 and leave MODESEL released; the ESP32 is updated automatically. Generic Bluepad32 and DynaMight manual recovery installers require two deliberate MODESEL holds. Do not interrupt programming; after verified PASS the RP2040 reboots. Back up the ESP32 before programming; combined images can replace
pairing/settings data. See the optional recovery ZIP's INSTALLATION.md or the
[hybrid installer guide](https://github.com/ChrisGPlugs/OGX-Mini-2026/blob/ChrisGPlugs-NeoPixel-PicoW/Firmware/RP2040/docs/Hybrid_Installer_Phase2.md).
The [NeoPixel WebApp](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/) can
export a diagnostic JSON report; review it before sharing publicly.
