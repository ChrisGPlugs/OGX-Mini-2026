# Hybrid installer – Phase 1: DynaMight DVD Dongle

**Purpose:** verify the existing RP2040 USB-to-UART programming bridge on the
physical BT v2.1 and v2.2 boards before designing an embedded ESP32 updater.
No automatic flash writes, bootloader changes, or Bluetooth changes are
introduced by this phase. The USB-only dongle has no ESP32 to program.

## Prepare

- Use a Linux host and a known working data USB cable. Close the WebApp and
  serial terminals. Disconnect other adapters to avoid selecting the wrong port.
- If possible, back up the ESP32 using the original working RP2040 bridge
  before replacing either firmware. Keep a copy of the original matched
  RP2040 UF2 and ESP32 BIN for recovery.
- Our firmware build target is `DYNAMIGHT_DVD_DONGLE`. Download the matching
  UF2 and combined ESP32 BIN from the same CI commit if testing our firmware.
  Do not substitute a standard Pico or generic hybrid UF2.
- Install esptool 5 in an isolated Python environment:

```sh
python3 -m venv .ogx-esp
source .ogx-esp/bin/activate
python -m pip install 'esptool>=5,<6'
```

Check permissions on the USB serial device (often the `dialout` group).
Use `ls -l /dev/serial/by-id/` and `ls /dev/ttyACM*` to identify the actual
port; it may not be ttyACM0.

## 1. Read-only probe

Start with the adapter unplugged. From the repository root, start the command,
then hold **MODESEL** on the RP2040 side while plugging in USB. Release after
the serial device appears. Do not press ESP-BOOT for this test.

```sh
python Tools/FirmwareManager/bridge_probe.py --port /dev/ttyACM0 --wait 30
```

The RP2040 samples MODESEL at boot, holds ESP IO0 low during EN reset, then
starts a CDC UART bridge. Its line-state callback ignores DTR/RTS for the first
five seconds. The helper waits for the chosen device to appear and uses
`--before no-reset` to avoid disturbing the already-entered ESP32 bootloader.
If the probe does not connect, unplug, check the port and repeat. Do not
repeatedly try a flash write. After the guard interval, testing `--auto-reset`
is a separate experiment (the current bridge has a nonstandard DTR/RTS
mapping; do not assume automatic entry works).

Record the detected ESP32 model, flash manufacturer/device and flash size.
Successful `flash-id` proves the data path works but not yet that writes work.

## 2. Full backup

Unplug and repeat the manual MODESEL entry with:

```sh
python Tools/FirmwareManager/bridge_probe.py --port /dev/ttyACM0 --wait 30 --backup dvd-dongle-v21-esp32-original.bin
```

At 115200 baud a multi-megabyte read may take several minutes. Keep USB
connected throughout. The helper reads the detected entire flash, refuses to
overwrite a previous backup and prints the file size and SHA-256. Confirm the
size matches the flash-id result. Repeat to a second filename and compare
the hashes before attempting any write. Keep these dumps private: they may
contain Bluetooth pairing data or other persistent device information.

## 3. Controlled programming (only after the backup and hashes pass)

This is a manual hardware test, not part of the read-only helper. It changes
the ESP32 image and may replace settings or pairing data. If the original
firmware's recovery path or the matching images are unavailable, stop here.
Use the correct board's paired combined BIN, at offset zero.

First install our matching RP2040 UF2 via its BOOTSEL mass-storage mode.
Enter the UART bridge again with MODESEL and, using the same successful
boot-entry method, run (substitute actual port and filename):

```sh
python -m esptool --chip esp32 --port /dev/ttyACM0 --baud 115200 --before no-reset --after no-reset write-flash 0x0 OGX-Mini-DYNAMIGHT_DVD_DONGLE-ESP32-COMMIT.combined.bin
```

Prepare the command in advance; start it promptly on USB enumeration. Check
that esptool reports successful verification. Do not use erase-flash, force
options or flash an image of unknown origin. Unplug, release MODESEL and
reconnect normally (no completion marker is needed for a non-retail build).
If normal operation fails, retain the logs and original firmware / backup;
do not blindly repeat the write.

## Acceptance checklist (each PCB revision independently)

- [ ] MODESEL causes a USB serial port to appear.
- [ ] Probe identifies the ESP32 and its flash size.
- [ ] Two independent full reads match in size and SHA-256.
- [ ] Matched combined image writes and verifies.
- [ ] Normal boot resumes after unplug/reconnect.
- [ ] WebApp connects and displays the RP2040 build identity.
- [ ] Bluetooth controller pairs and input works.
- [ ] NeoPixel responds if actually fitted and wired.
- [ ] Three cold boots work without accidentally entering bridge mode.

Record board revision, UF2/BIN commit, flash size, command logs and any
failures. Only once this works should we design Phase 2: bundle the ESP32
image into a dedicated installer UF2 with board checks, flash layout,
image validation, progress reporting, recovery and a verified update path.

References: [esptool basic commands](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html)
and [advanced reset options](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/advanced-options.html).
