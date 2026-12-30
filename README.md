# OGX-Mini 2026 — ChrisGPlugs NeoPixel fork

An independent open-source firmware fork for RP2040/RP2350 gamepad adapters,
based on [MegaCadeDev's OGX-Mini 2026](https://github.com/MegaCadeDev/OGX-Mini-2026),
itself based on [wiredopposite's original OGX-Mini](https://github.com/wiredopposite/OGX-Mini).
The fork uses its own version series, starting with **v1.1.0-pre.1**. The next candidate is **v1.1.0-pre.2**; check the Releases page for published binaries.

- [Firmware prereleases](https://github.com/ChrisGPlugs/OGX-Mini-2026/releases)
- [NeoPixel settings WebApp](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/) ([source](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp))
- [Report a firmware issue](https://github.com/ChrisGPlugs/OGX-Mini-2026/issues)
- [Changelog](CHANGELOG.md)

## What's new in the NeoPixel fork

- Configurable WS2812B colour, brightness and status indication on supported boards.
  See [RGB status LED guide](Firmware/RP2040/docs/RGB_Status_LED.md).
- Versioned settings storage, fork identity, internal commit/build identification
  and exportable diagnostics.
- Targeted Xbox 1708/1914 Bluetooth compatibility fixes and safe PIO/DMA release.
- DynaMight DVD dongle support, matched firmware packages and ESP32 diagnostics.
  See [DynaMight guide](Firmware/RP2040/docs/DynaMight_DVD_Dongle.md).
- Faster verified hybrid update (460800 baud with pre-erase 115200 fallback), automatic reboot after successful programming, and expanded DynaMight BLE lifecycle diagnostics.
- Companion WebApp with Adapter, Profile, Testing and Diagnostics tabs, live input display, battery telemetry where reported, and timed two-motor rumble tests.
- Generic Bluepad32 RP2040/ESP32 manual installer (compiled; hardware validation pending).
  See [Hybrid packages](Firmware/RP2040/cmake/HYBRID_PACKAGES.md).

### Installing firmware

Choose the exact board target from the [prereleases](https://github.com/ChrisGPlugs/OGX-Mini-2026/releases).
Download just the single recommended UF2 for your board. Each UF2 carries the commit ID; verify it against SHA256SUMS.txt if needed.
The optional Hybrid-Recovery ZIP contains the extra standalone RP2040/ESP32 files and DynaMight manual installer in board-specific folders. It is not needed for routine installation.
For DynaMight use the `AutoHybridInstaller` UF2: flash it into BOOTSEL, leave MODESEL
released and allow it to program, verify and reboot. Normal subsequent boots do not
rewrite the ESP32. A manual installer is in the optional recovery ZIP. Generic Bluepad32
remains manual-only: hold MODESEL for 3 seconds at power-up, release, then hold for
1 second to confirm. Back up the ESP32 first. After verified PASS the installer
reboots after three seconds of continuous MODESEL release. Never interrupt programming.
See the [hybrid installation guide](Firmware/RP2040/cmake/HYBRID_PACKAGES.md). BlueRetro has a different
firmware and is not supported by this updater.

### Builds and releases

Pushes and pull requests targeting `ChrisGPlugs-NeoPixel-PicoW` run firmware rules,
settings/timing/RGB tests, the companion protocol contract comparison and selected
board builds. A main-branch commit ending in `[release candidate]` builds all 15 boards without publishing. In **Actions → Build and Release → Run workflow**, select one board
or `ALL` for artifacts, or explicitly select `publish_release` on the main
NeoPixel branch to build every target and publish a prerelease only after all
checks pass. All-board candidate runs also assemble and validate the exact public asset set without publishing: one recommended UF2 per board, a single optional Hybrid-Recovery ZIP and SHA-256 manifest. DynaMight uses the automatic installer; generic Bluepad32 remains manual-only. Individual development artifacts remain available in Actions.

---

![OGX-Mini Boards](images/logo.png "OGX-Mini Boards")

Firmware for the RP2040/RP2350, capable of emulating gamepads for several game consoles. The tree targets many boards from the original project (Adafruit Feather USB Host, Pi Pico / Pico 2 / Pico W / Pico 2 W, Waveshare RP2040-Zero / RP2350-USB-A / RP2350-Zero, Seeed XIAO RP2040, RP2354, Pico/ESP32 hybrid, 4-Channel RP2040-Zero, and others). **Fork hardware validation and issue guidance** are limited to the boards listed in [Support policy](#support-policy).

## Support policy

This is a community prerelease, not an official upstream release. Hardware
validation for this fork has concentrated on **Raspberry Pi Pico W, Pico 2 W
and DynaMight DVD Dongle**, using Xbox 1708 and 1914 and selected PlayStation
controllers. The **Waveshare RP2350-USB-A** was also tested with wired controllers,
but repeated disconnect/reconnect and Xbox mode switching remain intermittent;
press reset after reconnecting if necessary. Other builds retain inherited
support but are not all independently hardware tested. DynaMight idle reconnect and NVIDIA Shield pairing can be intermittent; see [project status](docs/PROJECT_STATUS.md). Battery telemetry is not available on every controller.

Please report reproducible issues on this fork, including the exact board,
controller model, firmware version/commit, output mode, expected and actual
behaviour, and steps to reproduce. Export the diagnostic JSON when possible,
preferably while the issue is present and before resetting. Review reports
before posting publicly. See [Support issue requirements](Firmware/RP2040/docs/Support_Issue_Requirements.md).
Community testing and pull requests are welcome; support for every controller
or board variant cannot be guaranteed.

[**Visit the NeoPixel web app here**](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/) to change your mappings and deadzone settings. To pair the OGX-Mini with the web app via USB, plug your controller in, then connect it to your PC, hold **Start + Left Bumper + Right Bumper** to enter web app mode. Click "Connect via USB" in the web app and select the OGX-Mini. You can also pair via Bluetooth, no extra steps are needed in that case. The web app also shows each controller's link health and saves a diagnostics report to attach to support issues: see the [Web app guide](Firmware/RP2040/docs/Web_App_Guide.md). 

## Documentation

| Category | Where to look |
|----------|----------------|
| **Support & contributing** | [Support issue requirements](Firmware/RP2040/docs/Support_Issue_Requirements.md), [Building from source](Firmware/RP2040/docs/Building_From_Source.md), [Firmware architecture](Firmware/RP2040/docs/Firmware_Architecture.md), [Adding supported controllers](Firmware/RP2040/docs/Adding_Supported_Controllers.md), [Support policy](#support-policy) |
| **Feature guides** | [SteamOS / Bazzite](Firmware/RP2040/docs/SteamOS_Bazzite_Output_Mode.md), [PS3/PS4 motion](Firmware/RP2040/docs/PS3_PS4_Motion_Controls.md), [Wii mode](Firmware/RP2040/docs/Wii_Mode_Guide.md), [GPIO pinouts](Firmware/RP2040/docs/GPIO_Output_Pinout_and_Mappings.md) |
| **Reference** | [Wired controllers](Firmware/RP2040/docs/Wired_Controllers.md), [Victrix Gambit](Firmware/RP2040/docs/Victrix_Gambit.md), [Flydigi APEX 4 Wukong](Firmware/RP2040/docs/Flydigi_APEX4_Wukong.md), [GameSir Cyclone 2](Firmware/RP2040/docs/GameSir_Cyclone2.md), [GameSir G7 Pro](Firmware/RP2040/docs/GameSir_G7Pro.md), [Controller mappings](Firmware/RP2040/docs/Controller_Mappings.md) |
| **Technical notes** | [Firmware architecture](Firmware/RP2040/docs/Firmware_Architecture.md), [Planned additions](Firmware/RP2040/docs/Planned_Additions.md), [IMPROVEMENTS.md](Firmware/RP2040/docs/IMPROVEMENTS.md), [CHANGELOG.md](CHANGELOG.md) |
| **Research / planning** | [docs/](docs/README.md) (input research, retro wiring, other projects’ modes) |

**Full index (all firmware docs):** [Firmware/RP2040/docs/README.md](Firmware/RP2040/docs/README.md)

## Supported platforms
- Original Xbox
- Playstation 3
- Nintendo Switch 1 & 2 (docked) — **Switch Pro Controller** emulation over USB
- XInput (Xbox 360, UsbdSecPatch no longer required)
- Playstation Classic
- DInput
- **SteamOS / Bazzite** — Linux desktop / Steam Deck (desktop mode): **DualSense** USB gamepad + **touchpad → HID mouse** (see [SteamOS / Bazzite output mode](Firmware/RP2040/docs/SteamOS_Bazzite_Output_Mode.md))
- **PS3 / PS4 motion** — Sixaxis / accelerometer passthrough from DS4, DualSense, Switch Pro, and Wii Remote for use with **authentication dongles** (e.g. Brook). **PS4 mode is not native PS4 console output** — licensed PS4 auth is not supported by this firmware (see [PS3 / PS4 motion controls](Firmware/RP2040/docs/PS3_PS4_Motion_Controls.md))
- Wii U (GameCube Adapter) — **only output mode tested and supported for multi-controller builds** (`MAX_GAMEPADS` > 1; see [Multi-controller builds](#multi-controller-builds-max_gamepads--1))
- **Wii (Wiimote)** — Pico W / Pico 2 W only; build with `-DOGXM_FIXED_DRIVER=WII`. See [Wii Mode Guide](Firmware/RP2040/docs/Wii_Mode_Guide.md).
- **PlayStation 1 & 2** — GPIO output to a console controller cable. **Intended use:** **Pico W** or **Pico 2 W** + Bluetooth pad, wired to a PS1/PS2 controller cable plugged into the console (wireless adapter). **USB-A / wired USB host input on those boards does not work in these builds and is out of scope.** See [GPIO pinouts](Firmware/RP2040/docs/GPIO_Output_Pinout_and_Mappings.md).
- **Dreamcast** — GPIO output over Maple Bus to a console controller cable. **Intended use:** **Pico W** or **Pico 2 W** + Bluetooth pad, wired to a Dreamcast controller cable. **USB-A / wired USB host input does not work in these builds and is out of scope.**
- **GameCube / Wii (GameCube ports)** — GPIO output over single-wire JoyBus to a console controller cable. **Intended use:** **Pico W** or **Pico 2 W** + Bluetooth pad, wired to a GameCube controller cable. **USB-A / wired USB host input does not work in these builds and is out of scope.** **Build-only (no combo):** use `-DOGXM_FIXED_DRIVER=GAMECUBE`; see below.
- **Nintendo 64** — GPIO output to a console controller cable. **Intended use:** **Pico W** or **Pico 2 W** + Bluetooth pad, wired to an N64 controller cable plugged into the console (wireless adapter). **USB-A / wired USB host input does not work in these builds and is out of scope.** **Build-only (no combo):** use `-DOGXM_FIXED_DRIVER=N64`; see below.

![Supported platforms](images/platform-list.png "Supported platforms")

**RP2040 output modes:** **USB device:** XInput (Xbox 360 + XSM3), DInput, PS3, **PS4 (DualShock 4 USB gadget for motion on auth dongles — not licensed PS4 console output)**, **STEAM (SteamOS / Bazzite — DualSense + touchpad mouse)**, **Switch Pro** (Nintendo Switch Pro Controller emulation), Wii U, **Wii (Wiimote, build-option only)**, Xbox OG (Gamepad / Steel Battalion / XRemote), PS Classic, Web App. **GPIO (no USB device):** PS1/PS2, Dreamcast, GameCube, N64 — intended for **Pico W / Pico 2 W** as a wireless bridge (**Bluetooth in** → GPIO out on a hacked controller cable). **USB-A / wired USB host input on those boards is unsupported for these modes.** **Wii, GameCube, and N64 are not in the combo list** — use a dedicated build for those modes (see below).

## Changing platforms
By default the OGX-Mini will emulate an OG Xbox controller, you must hold a button combo for 3 seconds to change which platform you want to play on. Your chosen mode will persist after powering off the device. 

Start = Plus (Switch) = Options (Dualsense/DS4)

- XInput (Xbox 360)
    - Start + Dpad Up 
- Original Xbox
    - Start + Dpad Right
- Original Xbox Steel Battalion
    - Start + Dpad Right + Right Bumper
- Original Xbox DVD Remote
    - Start + Dpad Right + Left Bumper
- Switch (Pro Controller emulation)
    - Start + Dpad Down
- PlayStation 3
    - Start + Dpad Left
- PlayStation 4 motion (DualShock 4 USB gadget for auth dongles — **not** licensed PS4 console output)
    - Start + Left Bumper + D-pad **Left**
    - Made so **motion controls** work through an **authentication dongle** (e.g. Brook Wingman). This firmware does **not** perform PS4 authentication; plug OGX into a licensed dongle, then the dongle into the PS4.
- DInput
    - Start + Right Bumper + Dpad Left
- SteamOS / Bazzite (DualSense USB + touchpad mouse)
    - Start + Left Bumper + D-pad **Up**
- PlayStation Classic
    - Start + A (Cross for PlayStation and B for Switch gamepads)
- PlayStation 1 / PlayStation 2 (GPIO output)
    - Start + B — **Pico W / Pico 2 W + controller cable**; Bluetooth input only (USB-A host out of scope)
- Dreamcast (GPIO output)
    - Start + Y — **Pico W / Pico 2 W + controller cable**; Bluetooth input only (USB-A host out of scope)
- Wii U (GameCube Adapter)
    - Start + Left Bumper + D-Pad Down
- Web Application Mode
    - Start + Left Bumper + Right Bumper

**Wii, GameCube, and N64 are not selectable by combo.** Use a dedicated build for those modes:

- **Wii (Wiimote):** `-DOGXM_FIXED_DRIVER=WII`. See [Wii Mode Guide](Firmware/RP2040/docs/Wii_Mode_Guide.md).
- **GameCube (GPIO):** `-DOGXM_FIXED_DRIVER=GAMECUBE` on **Pico W** or **Pico 2 W**. Wire the Pico to a GameCube controller cable and plug that into the console; pair a Bluetooth pad for wireless play. **USB-A / wired USB host input does not work in these builds and is out of scope.** Example:  
  `cmake -DOGXM_BOARD=PI_PICO2W -DCMAKE_BUILD_TYPE=Debug -DOGXM_FIXED_DRIVER=GAMECUBE ..` then `ninja`. Flash `OGX-Mini-*-GAMECUBE.uf2`. Use `PI_PICOW` for Pico W.
- **N64 (GPIO):** `-DOGXM_FIXED_DRIVER=N64` on **Pico W** or **Pico 2 W**. Wire the Pico to an N64 controller cable and plug that into the console; pair a Bluetooth pad for wireless play. **USB-A / wired USB host input does not work in these builds and is out of scope.** Example:  
  `cmake -DOGXM_BOARD=PI_PICO2W -DCMAKE_BUILD_TYPE=Debug -DOGXM_FIXED_DRIVER=N64 ..` then `ninja`. Flash `OGX-Mini-*-N64.uf2`. Use `PI_PICOW` for Pico W.

**PS1/PS2 and Dreamcast (GPIO)** use the same intended setup: **Pico W / Pico 2 W** + Bluetooth input + wires to the matching controller cable into the console. Do not expect the board’s **USB-A / PIO USB host** port to work as controller input in these retro GPIO builds.

GPIO mode input on Pico W / Pico 2 W is **Bluetooth** only for these modes. No combo switching in fixed Wii / GameCube / N64 builds.

After a new mode is stored, the RP2040 will reset itself so you don't need to unplug it.

## Disconnecting Controllers
For most controllers pressing and holding Start+Select (+/-, etc) for the controller will disconnect it and restart pairing mode.
For the OUYA controller there is no Start+Select, the disconnection combo has been set to L3+R3.

## Supported devices

**Input compatibility:** The controller lists below describe inherited project support; not every device has been independently tested in this fork.

### Wired controllers (USB input)
See [**Wired Controllers**](Firmware/RP2040/docs/Wired_Controllers.md) for a full list by driver type. The following work when the adapter is outputting to any supported platform (Xbox, Switch, XInput, PS3, DInput, **SteamOS / Bazzite**, **PS1/PS2**, **Dreamcast**, **GameCube**, **N64**, etc.):
- Original Xbox Duke and S
- Xbox 360, One, Series, and Elite
- **Razer Atrox Arcade Stick** (Xbox One `1532:0a00`, Xbox 360 `24c6:5000`; wired USB host)
- Dualshock 3 (PS3)
- Dualshock 4 (PS4)
- Dualsense (PS5)
- Nintendo Switch Pro
- Nintendo Switch wired (including **Switch 2** family — **Pro 2** `0x2069`, **Joy-Con 2** `0x2066`/`0x2067`; **wired USB** or **Bluetooth LE** on Pico W / Pico 2 W; see [Wired Controllers](Firmware/RP2040/docs/Wired_Controllers.md) and [IMPROVEMENTS — Switch 2 BLE](Firmware/RP2040/docs/IMPROVEMENTS.md#nintendo-switch-2--bluetooth-pico-w--pico-2-w))
- Nintendo 64 Generic USB
- Playstation Classic
- Generic DInput
- Generic HID (mappings may need to be editted in the web app)
- **Flydigi Vader 5 Pro** — **Supported** over **wired USB** and the Flydigi **2.4 GHz USB dongle** (physically confirmed; existing XInput / DInput host paths). **Bluetooth** and **NS (Switch) mode** are **not supported** — use USB or the dongle in a supported PC / XInput / DInput mode.
- **Flydigi APEX 4 Elite — Black Myth: Wukong Edition** — **Wired USB / PC Mode: Supported**. Full mode matrix (Bluetooth Android / iOS / PC / Switch, 2.4 GHz untested): [Flydigi APEX 4 Wukong](Firmware/RP2040/docs/Flydigi_APEX4_Wukong.md).
- **GameSir Cyclone 2** — **Supported** wired (XInput / Switch / DS4), 2.4 GHz dongle (Switch / DS4 / Android/iOS), and direct Bluetooth (Switch / DS4 / Android/iOS; no BT XInput): [GameSir Cyclone 2](Firmware/RP2040/docs/GameSir_Cyclone2.md).
- **GameSir G7 Pro** (`3537:1022`) — **Supported** wired HID via dedicated `GameSirG7ProHost`, and Classic Bluetooth via `GameSirG7ProBt`. **Press Home once after connecting via USB** so the controller finishes connecting properly: [GameSir G7 Pro](Firmware/RP2040/docs/GameSir_G7Pro.md).
- **SCUF Instinct** — **Supported** wired USB (Xbox / XInput path) and **Bluetooth LE** on Pico W / Pico 2 W / RP2354 (same Xbox Series HOGP path as first-party Series pads).
- **Razer Wolverine V3 Tournament Edition** — **Supported**, **wired USB only** (Xbox / XInput path; no Bluetooth on this model).
- **Victrix Gambit Tournament Controller / Gambit Prime** — **Supported**, **wired USB only** (Xbox GIP, `0E6F:0250` physically verified). Press **Home / Xbox once** after connecting to wake the controller: [Victrix Gambit](Firmware/RP2040/docs/Victrix_Gambit.md).

Note: Third-party controllers that change VID/PID by mode or batch may not work correctly and are **not** a focus for new support.

### Wireless adapters
- Xbox 360 PC adapter (Microsoft)
- **Flydigi Vader 5 Pro 2.4 GHz dongle** — **Supported** (physically confirmed with the Vader 5 Pro)
- Adapters that present as standard Switch / XInput / PlayStation devices may work; third-party dongles are best-effort only (see [Support policy](#support-policy)).

### Wireless Bluetooth controllers (Pico W & ESP32)
**Note:** Bluetooth functionality is in early testing; some controllers may have quirks. BT pads work as input in **any** USB output mode (OG Xbox, XInput, PS3, Switch, etc.) on Pico W / Pico 2 W, and also when outputting over **GPIO** to **PS1/PS2**, **Dreamcast**, **GameCube**, or **N64** (same as wired USB in those modes).

**DualShock 3 (PS3) — USB pairing to the adapter’s Bluetooth (Pico W / Pico 2 W / RP2354):** The DS3 does not pair like a normal Bluetooth device. If you plug a **DualShock 3 into the adapter’s USB host port** while the firmware is running, it will **automatically program the controller with this adapter’s Bluetooth address** (HID feature **0xF5**, same mechanism as the [Bluepad32 sixaxispairer](https://bluepad32.readthedocs.io/en/latest/pair_ds3/) tool — restored in **v1.0.0.12a** as a sync SET after wired enable). Then **unplug the USB cable** and press the **PS** button to connect wirelessly. If the radio was not ready at the moment the pad enumerated, pairing is retried on the next input reports until the address is available.

**Pico W / Pico 2 W — important for DualShock 4 (DS4):** DS4 uses **Classic Bluetooth (BR/EDR)**. The same CYW43 radio also runs **BLE advertising** for the **phone / web app**. Running both at once often **drops the DS4 link** seconds after connect (blue LED then off). Firmware therefore **pauses BLE advertising** while a **Classic BT** gamepad is connected (DS4, DS3 over BT, Xbox 360 wireless adapter style links). **DualSense** and **Xbox Series (BLE)** mostly use **LE** and are unaffected by that pause.

| Situation | What to do |
|-----------|------------|
| Use **DS4 / Classic BT** pad | Connect and play; web app BLE discovery is off until that pad disconnects. |
| Use **Bluetooth** in the **web app** | Disconnect **Classic BT** controllers first, **or** plug the adapter in via **USB** and use **Connect via USB** in the app. |

Full technical detail: **[Firmware/RP2040/docs/IMPROVEMENTS.md](Firmware/RP2040/docs/IMPROVEMENTS.md)** → *Pico W / Pico 2 W — DualShock 4 and Classic Bluetooth stability*.

**Nintendo Switch 2 (Pico W / Pico 2 W):** **Switch 2 Pro** (PID **0x2069**) and **Joy-Con 2** Left (**0x2067**) / Right (**0x2066**) use a **custom BLE GATT protocol** (not standard gamepad HID). Put the controller in **pairing / SYNC** mode; the adapter discovers and connects automatically — **do not** pair it in your PC or phone Bluetooth settings first. **Joy-Con 2:** pair **Left** first, then **Right** while left stays connected — both merge into **player 1** like on a Switch. **Home** maps to **PS / Guide (SYS)** on PS3, XInput, OG Xbox, etc. Protocol credits: [Nadeflore/switch2-controllers](https://github.com/Nadeflore/switch2-controllers), [TommyWabg/switch2-controllers-windows10-gyro](https://github.com/TommyWabg/switch2-controllers-windows10-gyro), and [BlueRetro #1249](https://github.com/darthcloud/BlueRetro/issues/1249). Details: [IMPROVEMENTS — Switch 2 Bluetooth](Firmware/RP2040/docs/IMPROVEMENTS.md#nintendo-switch-2--bluetooth-pico-w--pico-2-w).

**Steam Controller 2026 / Triton (Pico W / Pico 2 W / RP2354 BT):** Hold **RB + B + Steam** for BLE pairing (`28de:1303`, HID-over-GATT). **Remove/disconnect it from PC or phone Bluetooth first** — only one host can own the link. Uses **LE Secure Connections**. **View → Start**, **Menu → Back/Select**, **Steam → Guide / SYS**. Details: [IMPROVEMENTS — Steam Controller 2026](Firmware/RP2040/docs/IMPROVEMENTS.md#steam-controller-2026-triton--bluetooth).

**Flydigi APEX 4 Elite — Black Myth: Wukong Edition (Pico W / Pico 2 W / RP2354 BT):** Physically tested Bluetooth modes:

| Mode | Status | Known limitations |
|------|--------|-------------------|
| **PC** | Supported | None known |
| **Android** | Supported with limitation | Home button does not work |
| **iOS** | Supported with limitation | Home button does not work |
| **Switch** | Supported with limitation | Back Remap Buttons do not work |

**2.4 GHz USB dongle:** Untested — the wireless dongle was not available during implementation, so compatibility is currently unknown. Full matrix (including wired PC Mode): [Flydigi APEX 4 Wukong](Firmware/RP2040/docs/Flydigi_APEX4_Wukong.md).

**GameSir Cyclone 2 (Pico W / Pico 2 W / RP2354 BT):** Physically tested Bluetooth modes — **Switch**, **DS4**, and **Android/iOS** working. Direct Bluetooth XInput is not supported (use those input personalities and let OGX output Xbox 360 / XInput). Also supported over wired USB and the GameSir 2.4 GHz dongle. Full matrix: [GameSir Cyclone 2](Firmware/RP2040/docs/GameSir_Cyclone2.md).

**GameSir G7 Pro (Pico W / Pico 2 W / RP2354 BT):** **Supported** over Classic Bluetooth (name `GameSir-G7 Pro`, Report `0x07`). Also **Supported** over wired USB (`3537:1022`); **press Home once after plugging in USB** so the controller connects properly. Details: [GameSir G7 Pro](Firmware/RP2040/docs/GameSir_G7Pro.md).

**SCUF Instinct (Pico W / Pico 2 W / RP2354 BT):** **Supported** over **Bluetooth LE** (Xbox Series–compatible HOGP; DIS reports Microsoft **`045e:0b13`**). Put the pad in wireless pairing mode; do **not** leave it bonded to a PC/phone first. Same stack path as first-party **Xbox Series BLE** (Just Works, seeded Report Map on CYW43). **Wired USB** also works via the Xbox / XInput host path.

**First-party / regularly maintained (Bluetooth):**
- Xbox Series, One, and Elite 2
- **SCUF Instinct** (BLE; see note above)
- Dualshock 3
- Dualshock 4
- Dualsense
- Switch Pro
- **Switch 2 Pro** and **Joy-Con 2 (L/R)** (BLE on Pico W / Pico 2 W / RP2354; wired USB also supported)
- **Flydigi APEX 4 Black Myth: Wukong** (see mode table above)
- **GameSir Cyclone 2** (see note above)
- **GameSir G7 Pro** (see note above)
- Wii U Pro
- Wii Remote
   - Supported Extensions:
      - Gamepad
      - Nunchuck
      - GameCube Controller

**May work (Bluepad32 / community; additional hardware validation needed):**
- Steam (original SC)
- **Steam Controller 2026 (Triton)** — BLE on Pico W / Pico 2 W / RP2354
- Stadia
- 8BitDo Ultimate Wireless (Switch layout)
- **8BitDo Pro 2 / SN30 Pro** — if used, prefer **Switch** or **Android (D-input)** mode (not Windows/X-input). See [IMPROVEMENTS — 8BitDo Bluetooth](Firmware/RP2040/docs/IMPROVEMENTS.md#8bitdo-pro-2--sn30-pro--bluetooth-pico-w--pico-2-w). See upstream discussion ([#86](https://github.com/MegaCadeDev/OGX-Mini-2026/issues/86)).

Please visit [**this page**](https://bluepad32.readthedocs.io/en/latest/supported_gamepads/) for a more comprehensive list of Bluepad32 gamepads and Bluetooth pairing instructions.

# Inherited features from MegaCadeDev

Version history and release notes are in **[CHANGELOG.md](CHANGELOG.md)**. For detailed firmware improvements — **PS3**, **XInput / XSM3**, **OG Xbox**, **PS2/OPL**, **latency**, **SteamOS / Bazzite (STEAM mode)**, **PS3 / PS4 motion passthrough**, **Pico W Bluetooth (DS4 Classic BT, BLE coexistence, Xbox Series BLE, Switch 2 Pro + Joy-Con 2 BLE, Steam Controller 2026 / Triton, DualShock 3 USB→BT auto-pair)**, **Pico W / Pico 2 W PIO USB wired unplug detection**, etc. — see **[Firmware/RP2040/docs/IMPROVEMENTS.md](Firmware/RP2040/docs/IMPROVEMENTS.md)**.

Highlights:

- **Steam Controller 2026 (Triton) over Bluetooth** — Pair with **RB + B + Steam** on Pico W / Pico 2 W / RP2354 (**`28de:1303`**). Requires LE Secure Connections; disconnect from any PC/phone first. **View → Start**, **Menu → Back**, **Steam → Guide**. Details: [IMPROVEMENTS — Steam Controller 2026](Firmware/RP2040/docs/IMPROVEMENTS.md#steam-controller-2026-triton--bluetooth).

- **DualShock 3 — USB → Bluetooth auto-pair (restored in v1.0.0.12a)** — Plug a DS3 into the adapter’s USB host port to program it with this unit’s BD_ADDR (**feature `0xF5`**), then unplug and press **PS**. Details: [Wireless Bluetooth](#wireless-bluetooth-controllers-pico-w--esp32), [IMPROVEMENTS — DS3 USB pairing](Firmware/RP2040/docs/IMPROVEMENTS.md#dualshock-3--automatic-usb-programming-for-bluetooth-pairing).

- **XInput / Xbox 360 — stock stick feel (#38)** — In **XInput mode**, default (non–WebApp-customized) sticks get a milder 360-like deadzone/curve so Series pads are less twitchy. Details: [IMPROVEMENTS — stock stick feel](Firmware/RP2040/docs/IMPROVEMENTS.md#xinput--xbox-360--stock-stick-feel).

- **Switch mode — HD rumble to input pads** — Console HD rumble is decoded and forwarded to Bluetooth/USB input pads (DualSense, Xbox, etc.). Details: [IMPROVEMENTS — Switch HD rumble](Firmware/RP2040/docs/IMPROVEMENTS.md#switch-mode--hd-rumble-passthrough).

- **Pico W / Pico 2 W / RP2354 — USB resume restores BT pairing** — After console USB standby, scans restart without unplugging the dongle. Details: [IMPROVEMENTS — USB resume pairing](Firmware/RP2040/docs/IMPROVEMENTS.md#pico-w--pico-2-w--rp2354-bt--usb-resume-restores-pairing-scans).

- **Two adapters on Xbox 360** - Multiple adapters can now enumerate
  as independent controllers in XInput mode. Each board derives a unique USB
  serial and XSM3 identification serial from its Pico unique board ID, so the
  same UF2 can be flashed to multiple adapters without them being treated as
  duplicate controllers. Confirmed with a Raspberry Pi Pico 2 W and an RP2040-ZERO.
  four-adapter / USB hub testing pending. See [IMPROVEMENTS — Summary](Firmware/RP2040/docs/IMPROVEMENTS.md#summary).

- **Two adapters on other consoles** — **Not supported yet** as two independent players: units share the same USB identity (VID/PID / serial). Use **one OGX + a native or other-brand pad**, or a **multi-port** host. See [IMPROVEMENTS — Summary](Firmware/RP2040/docs/IMPROVEMENTS.md#summary).

- **PS3 / PS4 motion (tilt / IMU passthrough)** — **PS3** and **PS4** modes forward accelerometer (and gyro where available) from **DualShock 4**, **DualSense**, **Switch Pro**, and **Wii Remote** (BT/USB where supported). **PS4 mode is for motion on authentication dongles** (DualShock 4 USB gadget profile); it is **not** native/licensed PS4 console output — PS4 auth is **not supported directly** by this firmware. **Switch Pro** output also passes motion through (Joy-Cons, single or merged pair, DS4, DualSense, Switch Pro), once the host enables the IMU ([IMPROVEMENTS.md — Switch Pro motion](Firmware/RP2040/docs/IMPROVEMENTS.md#switch-pro-output--motion)). For **real PS3/PS4 consoles**, use a **licensed USB authentication dongle** between OGX-Mini and the console — **tested with [Brook Wingman XE 2 Converter](https://www.brookaccessories.com/products/wingman-xe2)** (works on **PS3** and **PS4**). Details: [PS3 / PS4 motion controls](Firmware/RP2040/docs/PS3_PS4_Motion_Controls.md), [IMPROVEMENTS.md — motion passthrough](Firmware/RP2040/docs/IMPROVEMENTS.md#ps3--ps4-output--motion-passthrough).

- **SteamOS / Bazzite (STEAM output mode)** — **Start + Left Bumper + D-pad Up** (~3 s), **web app**, or `-DOGXM_FIXED_DRIVER=STEAM` / build-script fixed mode. USB enumerates as **Sony DualSense** (`054c:0ce6`) **plus** a separate **HID mouse** interface. **DualSense emulation:** passthrough of the real PS5 report when input is DualSense (BT or wired USB); other controllers get a **synthesized** DualSense report (Cross/Circle/Square/Triangle, L1/R2, Share/Options, PS). **Touchpad → mouse:** DualSense touchpad drag moves the desktop cursor; tap = left click. Controllers without a touchpad are gamepad-only. Works with **Bluetooth** (Pico W / Pico 2 W) or **wired USB** input. Details: [SteamOS / Bazzite output mode](Firmware/RP2040/docs/SteamOS_Bazzite_Output_Mode.md), [IMPROVEMENTS.md — STEAM mode](Firmware/RP2040/docs/IMPROVEMENTS.md#steam-mode--steamos--bazzite-linux-desktop), [Controller_Mappings.md — STEAM](Firmware/RP2040/docs/Controller_Mappings.md#steamos--bazzite-steam-mode).

- **Pico W / Pico 2 W — PIO USB wired unplug:** When you unplug the gamepad from the adapter’s USB host port, the firmware now **detects disconnect reliably** even though PIO USB owns D+/D− (GPIO line state often never shows a true “disconnected” idle). Detection uses **debounced** hints: **HCD port connect status**, **no TinyUSB configured device** (all `tuh_mounted` addresses), and **no host input reports** for a few seconds — so the TinyUSB/PIO host can **tear down**, **GPIO line IRQ monitoring** can resume, and **Bluetooth pairing** can work again without power-cycling or “shorting” the port. Details: [IMPROVEMENTS.md — Pico W PIO USB unplug](Firmware/RP2040/docs/IMPROVEMENTS.md#pico-w--pico-2-w--pio-usb-wired-controller-unplug-detection).

*These are inherited upstream features and testing claims, not new validation results for the NeoPixel fork. Community tests are welcome.*

## Planned additions

Inherited roadmap items (original creator and MegaCadeDev) and researched projects such as the Xbox One/Series wireless dongle: **[Planned_Additions.md](Firmware/RP2040/docs/Planned_Additions.md)**.

## Hardware
For Pi Pico, RP2040-Zero, 4 channel, and ESP32 configurations, please see the hardware folder for diagrams.

The original OGX-Mini project includes an RP2040-Zero PCB for a small form-factor adapter. The gerber files, schematic, and BOM are in Hardware folder.

<img src="images/OGX-Mini-rpzero-int.jpg" alt="OGX-Mini Boards" width="400">

## Adding supported controllers

Community guide (VID/PID, report capture, new host drivers, button mapping, Debug UART logging): **[Adding_Supported_Controllers.md](Firmware/RP2040/docs/Adding_Supported_Controllers.md)**.

**Architecture:** New controllers get a **dedicated driver** by default. Do **not** modify an existing working driver to add a different pad — see [dedicated drivers](Firmware/RP2040/docs/Adding_Supported_Controllers.md#architecture-requirement--dedicated-drivers-for-new-controllers).

Fork support policy: [Support policy](#support-policy). Wired pad lists: [Wired Controllers](Firmware/RP2040/docs/Wired_Controllers.md). Victrix Gambit (wired GIP): [Victrix Gambit](Firmware/RP2040/docs/Victrix_Gambit.md). Flydigi APEX 4 (wired + BT modes): [Flydigi APEX 4 Wukong](Firmware/RP2040/docs/Flydigi_APEX4_Wukong.md). GameSir Cyclone 2 (wired + dongle + BT): [GameSir Cyclone 2](Firmware/RP2040/docs/GameSir_Cyclone2.md). GameSir G7 Pro (wired + Classic BT; press Home after USB): [GameSir G7 Pro](Firmware/RP2040/docs/GameSir_G7Pro.md).

## Build

Full walkthrough (required tools, clone, **all submodules**, **Pico SDK**, scripts, manual CMake, flash): **[Building_From_Source.md](Firmware/RP2040/docs/Building_From_Source.md)**.

### RP2040 (summary)

Prerequisites: **git**, **Python 3**, **CMake** (≥ 3.13), **Ninja**, **arm-none-eabi-gcc**, plus **Pico SDK 2.1.0** (not a submodule — see the build guide). CMake patches Bluepad32/BTStack and initializes some submodules during configure; you should still run `git submodule update --init --recursive` yourself.

#### Board options (OGXM_BOARD)

**Hardware validation:** See [Support policy](#support-policy) for this fork's tested hardware and known limitations. Other board options below are available for community testing.

Use one of these values for **`OGXM_BOARD`** in a manual build, or pick the same board from the build script’s numbered list:

- ```PI_PICO``` 
- ```PI_PICO2``` 
- ```PI_PICOW```  
- ```PI_PICO2W``` 
- ```RP2040_ZERO``` (Waveshare RP2040-Zero)
- ```RP2350_USB_A``` (Waveshare RP2350-USB-A)
- ```RP2350_ZERO``` (Waveshare RP2350-Zero)
- ```RP2040_XIAO``` (Seeed Studio XIAO RP2040)
- ```RP2354``` (RP2350 + **Pi Radio Module 2** / CYW43439 — **Bluetooth** wireless controllers like **Pico 2 W**, plus PIO USB host on **GP0/GP1**, LED **GP25**)
- ```ADAFRUIT_FEATHER``` use the board’s **USB Type-A** port for the controller; 5V enable is GPIO 18, D+/D− are GPIO 16/17. If the controller is not detected, plug it in **after** the board has booted and ensure the green 5V LED next to the USB-A port is on.)
- ```ESP32_BLUEPAD32_I2C``` (generic hybrid)
- ```DYNAMIGHT_DVD_DONGLE``` (DynaMight hybrid)
- ```ESP32_BLUERETRO_I2C``` 
- ```OGX_LIVE```
- ```EXTERNAL_4CH_I2C```

You can also set ```MAX_GAMEPADS``` (1–4; default **1**). **Multi-controller use is not supported for most output modes** — see [Multi-controller builds](#multi-controller-builds-max_gamepads--1). **Optional:** ```OGXM_FIXED_DRIVER``` to lock output mode (e.g. ```XINPUT```, ```PS3```, ```STEAM```, ```PS4```); ```OGXM_FIXED_DRIVER_ALLOW_COMBOS=ON``` to keep combos when fixed. ```MAIN_LOOP_DELAY_US``` (default ```0```) sets main-loop delay for lower CPU use (e.g. ```250```).

### Multi-controller builds (`MAX_GAMEPADS` > 1)

CMake option **`-DMAX_GAMEPADS=2`** (or **3** / **4**) builds firmware that can expose more than one emulated controller over USB. **Do not assume every output mode works correctly with multiple players.**

| Status | Output mode |
|--------|-------------|
| **Tested and supported** | **Wii U (GameCube Adapter)** — use **Start + Left Bumper + D-Pad Down**, or a fixed build with Wii U output. This is the **only** mode upstream maintainer testing confirmed for multi-controller use. |
| **Not supported** | **All other output modes** (XInput, Original Xbox, Switch Pro, PS3, PS4, SteamOS / Bazzite, DInput, PS Classic, GPIO modes, Web App, etc.) |

A multi-pad build may still **compile** with other modes available in the combo list, but those modes are **not tested**, **not intended** for more than one controller at a time, and **not supported** for multi-player setups. Bugs, missing players, wrong port assignment, or console rejection are expected if you use them that way.

**Recommendation:** Use **`-DMAX_GAMEPADS=1`** (default) unless you specifically need a Wii U GameCube Adapter multi-player adapter. For Xbox 360 local multiplayer, use one OGX-Mini per player, each adapter receives its own per-device XSM3/USB identity. See **Two adapters on Xbox 360** and **Two adapters on other consoles** under [Features new to this fork](#features-new-to-this-fork).

You'll need the tools listed in [Building_From_Source.md](Firmware/RP2040/docs/Building_From_Source.md). CMake scripts patch Bluepad32 and BTStack and initialize selected git submodules; clone with `--recursive` (or `git submodule update --init --recursive`) and install Pico SDK **2.1.0** before the first build.

#### Build scripts (recommended for new users)

We provide interactive build scripts so you can build firmware without memorizing CMake options:

| Platform | Command (run from project root) |
|----------|----------------------------------|
| **Linux / macOS** | `./scripts/build.sh` |
| **Windows (PowerShell)** | `.\scripts\build.ps1` |

The script will:

1. **Check prerequisites** — Verifies that `git`, `python3` (or `python`), `cmake`, `ninja`, and `arm-none-eabi-gcc` are installed. If something is missing, it prints install hints (e.g. `apt install` on Debian/Ubuntu, `brew install` on macOS, Chocolatey on Windows).
2. **Ask for your board** — Choose from a numbered list (Pi Pico, Pi Pico W, Pi Pico 2 W, RP2040-Zero, RP2350-Zero, RP2350-USB-A, XIAO, **RP2354**, Adafruit Feather, 4CH I2C, ESP32 hybrid, etc.).
3. **Ask for build type** — **Default** (all output modes available via button combos) or **Fixed output mode** (e.g. Wii, GameCube, N64, **STEAM**, PS4 — one mode only, no combo switching).
4. **Ask for configuration** — **Release** (smaller, faster) or **Debug** (UART logging for troubleshooting).

Build output (`.uf2`, `.elf`, etc.) is written to **`scripts/build/`**. To flash the board, copy the `.uf2` file from that folder to the Pico’s USB drive. If the build fails, the script can save a log to `scripts/build_log.txt` for debugging.

#### Manual build (CMake from command line)

If you prefer to run CMake yourself or use an IDE (e.g. VSCode CMake Tools), use the same options the scripts pass. Example (Windows, Pico W, Release):
```
git clone --recursive --branch ChrisGPlugs-NeoPixel-PicoW https://github.com/ChrisGPlugs/OGX-Mini-2026.git
cd OGX-Mini-2026/Firmware/RP2040
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOGXM_BOARD=PI_PICOW -DMAX_GAMEPADS=1
cmake --build build
```
Outputs (`.elf`, `.uf2`, etc.) are in the build directory; flash the `.uf2` to the board. Or use the GCC ARM toolchain and CMake Tools extension in VSCode.

**Latency:** The adapter sends the latest gamepad state whenever the USB endpoint is free (XInput and similar), and the main loop has no added delay by default, so the host gets updates at its poll rate with minimal latency. See [Firmware/RP2040/docs/IMPROVEMENTS.md](Firmware/RP2040/docs/IMPROVEMENTS.md#latency-reduction) for details.

Documentation is organized by category in **[Firmware/RP2040/docs/README.md](Firmware/RP2040/docs/README.md)** (feature guides, reference, support/contributing, technical notes) and **[docs/README.md](docs/README.md)** (research / planning).

### ESP32
Please see the Hardware directory for a diagram showing how to hookup the ESP32 to your RP2040.

You will need ESP-IDF v5.4.2, esptool, python3, and git installed. If you use VSCode, you can install the ESP-IDF extension and configure the project for ESP-IDF v5.4.2, it'll download everything for you and then you just click the build button at the bottom of the window.

When you build with ESP-IDF, Cmake will run a python script that copies the necessary BTStack files into the components directory, this is needed since BTStack isn't configured as an ESP-IDF component when you download it with git. 


## Acknowledgements

Thanks to [wiredopposite](https://github.com/wiredopposite/OGX-Mini) for the original project, [MegaCadeDev](https://github.com/MegaCadeDev/OGX-Mini-2026) for the 2026 upstream fork, [DynaMight1124](https://github.com/DynaMight1124/OGX-Mini) for the DVD dongle hardware and programming approach, and [felipearmat](https://github.com/felipearmat/OGX-Mini-improved) for the PIO USB resource-release work. All existing upstream and dependency licences and attribution remain in place.

## Other projects credited in the inherited firmware

- **[Sakura-Research-Lab/OGX-Mini-2026-Testing](https://github.com/Sakura-Research-Lab/OGX-Mini-2026-Testing)** — OG Xbox Guide button (tap/hold IGR/shutdown), board support for RP2350_ZERO, RP2040_XIAO, RP2354, and 8BitDo XInput (Xbox 360) LED keepalive fix.
- **[Joypad OS](https://github.com/joypad-ai/joypad-os)** — Reference for Xbox 360 (XSM3) authentication with retail consoles; XInput mode on 360 follows the same approach. Descriptors and XSM3 flow are aligned with joypad-os; single config, full XSM3 security string, init/verify in main loop; USB is initialized before Core1 so the 360 can enumerate while BT loads.
- **[Bluepad32](https://github.com/ricardoquesada/bluepad32)** — Bluetooth controller support (Pico W / Pico 2 W / RP2354).
- **[faithvoid](https://github.com/faithvoid)** — Xbox 360 controller vibration/rumble fix (host-side rumble handling, including wireless RUMBLE_ENABLE sequence).
- **[PicoGamepadConverter](https://github.com/wiredopposite/PicoGamepadConverter)** — Wii (Wiimote) output mode: approach of USB gamepad on PIO USB with Bluetooth reserved for the Wiimote link, and button/stick mappings for No Extension, Nunchuk, and Classic Controller report modes.
- **[retro-pico-switch](https://github.com/DavidPagels/retro-pico-switch)** — Reference for Nintendo Switch Pro Controller protocol and report layout (N64/GameCube → Raspberry Pi Pico → Switch via USB or Bluetooth). Used to align OGX-Mini’s Switch mode with correct Pro Controller button byte layout and emulation behavior.
- **[Nadeflore/switch2-controllers](https://github.com/Nadeflore/switch2-controllers)** — Foundational **Switch 2** BLE discovery, pairing, and GATT protocol work used to implement wireless **Switch 2 Pro** support on Pico W / Pico 2 W.
- **[TommyWabg/switch2-controllers-windows10-gyro](https://github.com/TommyWabg/switch2-controllers-windows10-gyro)** — Extended Switch 2 fork: **63-byte composed input report**, button bitfield, init/feature commands, and **Pro Controller** rumble packet format (fork of Nadeflore’s project).
- **[BlueRetro #1249](https://github.com/darthcloud/BlueRetro/issues/1249)** (darthcloud) — Community reverse engineering of Switch 2 **63-byte BLE reports** and GATT notify handles.
- **[SDL3 `SDL_hidapi_steam_triton`](https://github.com/libsdl-org/SDL/blob/main/src/joystick/hidapi/SDL_hidapi_steam_triton.c)** / [`controller_structs.h`](https://github.com/libsdl-org/SDL/blob/main/src/joystick/hidapi/steam/controller_structs.h) — Steam Controller 2026 (Triton) BLE report IDs, button bits, lizard mode, and rumble layout used for OGX Bluepad32 support.

## Licenses and third-party code

- **Xbox 360 console authentication:** XInput builds that work on retail Xbox 360 consoles use [libxsm3](https://github.com/InvoxiPlayGames/libxsm3) (Xbox Security Method 3). libxsm3 is licensed under the GNU Lesser General Public License v2.1 or later; see `Firmware/external/libxsm3/LICENSE.txt`. libxsm3 credits oct0xor, emoose (ExCrypt), and sanjay900; see `Firmware/external/libxsm3/README.md`.
- **Other dependencies:** See the root `LICENSE` file and the `Firmware/external` directory for Bluepad32, BTStack, TinyUSB, Pico SDK, and other third-party licenses.

