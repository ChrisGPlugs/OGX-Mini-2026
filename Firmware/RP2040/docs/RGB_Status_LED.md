# RGB status LED

This development branch enables external WS2812B support on all four Raspberry
Pi Pico targets (GP16 / physical pin 21) and uses the existing RGB pins on
ADAFRUIT_FEATHER, RP2040_ZERO, RP2350_ZERO, RP2350_USB_A, RP2040_XIAO and
EXTERNAL_4CH_I2C. Power the external LED appropriately and use a common ground
and a 3.3 V to 5 V logic level shifter if powered at 5 V.

In normal controller adapter modes hold Back/Select + LB + RB (no other buttons
or D-pad direction) for three seconds to cycle blue, green, red, cyan, magenta,
yellow, white, off. Release before cycling again. Colours are stored per adapter
using a separate versioned NVS key, not the controller profile or legacy adapter options.
The new colour is applied without an intentional reboot after safe flash storage succeeds.
If storage fails, the original colour is retained and the failure is logged.

| Status | RGB display |
| --- | --- |
| Boot | Red, 50% channel intensity |
| Full search / wired waiting | Red and selected colour alternating every 250 ms at 50%; red/off for red selection |
| Reduced Bluetooth search / wired waiting for 60 s | Selected colour at 5% for 100 ms every 3 s, otherwise off |
| Search stopped / wired controller mounted | Selected colour at 25% |
| Selected colour off | Off after initialization |

The existing Bluetooth scan policy and onboard LED are unchanged. In particular,
Bluetooth full search remains active if no controllers are connected; reduced
search is based on the existing scan policy, not a new idle timeout. Wii fixed
output retains its separate Wiimote LED callbacks (selected colour replaces the
legacy on colour); the colour-selection combo and heartbeat are not implemented
in that specialized runtime. Other GPIO-output modes require hardware testing.
Wired status follows the existing host-mounted indicator; four-channel and
wireless receiver combinations should be tested separately.

RGB state logic can be tested on a host with:
```sh
g++ -std=c++20 -Wall -Wextra -Werror -I Firmware/RP2040/src \
    Firmware/RP2040/tests/rgb_status_test.cpp -o /tmp/rgb_status_test
/tmp/rgb_status_test
```

## USB settings protocol (development)

The 64-byte existing WebApp frame and 9-byte header are unchanged. RGB adds
four commands, deliberately outside the existing adapter options and profile
commands. Bluetooth settings transport is not yet extended.

| Command | ID | Payload / response |
| --- | --- | --- |
| GET_RGB_INFO | 0x90 | Response: protocol version (1), flags, NUL-terminated board name, NUL-terminated firmware version |
| GET_RGB_SETTINGS | 0x91 | Response: 10-byte record below (RGB-capable targets only) |
| SET_RGB_SETTINGS | 0x92 | Request: 10-byte record; response: GET_RGB_SETTINGS after successful flash write |
| RGB_PREVIEW | 0x93 | Request: active (0/1), R, G, B; empty acknowledgement; expires after 2 s or USB serial disconnect |

GET_RGB_INFO flags: bit 0 = RGB settings; bit 1 = USB preview. A board with
no RGB returns zero flags. An older firmware may not answer the query. In that
case the WebApp must hide the new settings and keep legacy functions available.
For the new commands an unsupported operation or invalid record returns RESP_ERROR (0xFF).
Writes are explicit, never on connection or during preview.

Record v1 (all bytes unsigned):

| Index | Meaning | Valid range | Default |
| --- | --- | --- | --- |
| 0 | Version | 1 | 1 |
| 1–3 | R, G, B | 0–255 each | 0, 0, 255 |
| 4 | Enabled | 0/1 | 1 |
| 5 | Connected brightness (%) | 1–100 | 25 |
| 6 | Search brightness (%) | 1–100 | 50 |
| 7 | Heartbeat enabled | 0/1 | 1 |
| 8 | Heartbeat brightness (%) | 1–25 | 5 |
| 9 | Heartbeat interval (seconds) | 1–10 | 3 |

A disabled indicator remains off; a disabled heartbeat remains off during
reduced search. The controller combo cycles the palette without changing timing
or brightness. Custom colours return to blue on the next combo. A legacy
palette-only NVS record is migrated on load (without an immediate flash write).
Preview is transitory and does not persist. Save commits only changed values
and requires a live Core1 flash lockout registration. Neither command deliberately
reboots the adapter.

The WebApp must verify successful acknowledgement and read-back before reporting
a save, and must not treat a preview as a save. Fixed output modes without the
normal WebApp/LED worker are not supported for preview.
