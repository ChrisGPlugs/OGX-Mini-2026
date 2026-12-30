# DynaMight DVD Dongle BT (experimental)

Build `OGXM_BOARD=DYNAMIGHT_DVD_DONGLE` in the Actions selector. The RP2040
UF2 and ESP32 combined BIN are a matched pair. Do not flash only one chip or
mix this firmware with another fork. Back up the existing flash if possible.
Flash the merged ESP32 image at offset 0x0 using its serial bootloader.

Uses DynaMight1124's [V2.2 release](https://github.com/DynaMight1124/OGX-Mini/releases/tag/DVD_DONGLEv2.2)
published pinout: RP GPIO6/7 I2C, 12/13 UART, 3 bridge selection, 15 ESP IO0,
8 ESP EN. Older V2.1 routing is provisionally assumed to match (check the
actual PCB). ESP32 GPIO21/22 I2C at 400 kHz; GPIO4 WS2812B data.

V2.2 has the onboard LED/330 ohm resistor. On V2.1, GPIO4 (WROOM pad 26)
appears unrouted in the Gerber view; verify both layers, then connect a
single WS2812B DIN via a 330 ohm series resistor, power and ground. Use a
suitable logic-level shifter for a 5 V WS2812B. Do not assume the overlapping
existing RGB/power LED pads are a WS2812B footprint.

The RP2040 stores settings and computes the rendered colour; the ESP32 reads
it using an additional 32-byte I2C request (ID 4, first pad data byte is 0/1
connected), and receives R/G/B in the existing 8-byte response's three
reserved bytes. The physical GRB output is via RMT, not Pico PIO.
The RP2040 owns the saved output mode. DynaMight ESP32 sends only explicit
controller combo or Bluetooth settings requests (I2C ID 6), never its own
saved mode on boot. It reads the RP2040's actual mode with a dedicated ID 7
query for the Bluetooth settings display. The RP2040 ignores legacy periodic
SET_DRIVER packets on DynaMight; use matched firmware on both processors.
Button combos retain their existing supported mode list and hold duration.
The generic hybrid protocol and other targets remain unchanged.
No connection for 60 seconds results in the dim heartbeat display, not a
change to the ESP32 Bluetooth scan duty cycle.

Initial scope: Bluetooth controller input and existing hybrid output modes.
The hybrid's physical downstream USB host port is NOT enabled by this
experimental target. USB settings use the existing WebApp mode combo
(Start + LB + RB). LED palette uses Back + LB + RB.

The host tests check RGB settings/animation and wire record. Full RP2040 and
ESP32 compilation and hardware tests are required before considering it
supported. Credits: wiredopposite (OGX-Mini), MegaCadeDev (2026), DynaMight1124
(PCB/pinout), Felipearmat (ESP32 LED and WebApp feature inspiration).
