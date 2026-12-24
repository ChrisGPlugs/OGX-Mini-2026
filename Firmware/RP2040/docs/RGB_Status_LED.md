# RGB status LED

This development branch enables external WS2812B support on all four Raspberry
Pi Pico targets (GP16 / physical pin 21) and uses the existing RGB pins on
ADAFRUIT_FEATHER, RP2040_ZERO, RP2350_ZERO, RP2350_USB_A, RP2040_XIAO and
EXTERNAL_4CH_I2C. Power the external LED appropriately and use a common ground
and a 3.3 V to 5 V logic level shifter if powered at 5 V.

In normal controller adapter modes hold Back/Select + LB + RB (no other buttons
or D-pad direction) for three seconds to cycle blue, green, red, cyan, magenta,
yellow, white, off. Release before cycling again. Colours are stored per adapter
using a separate NVS key, not the controller profile or WebApp wire format.
The new colour is applied without an intentional reboot. If safe flash storage
fails, the colour remains active until reboot and the failure is logged.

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
