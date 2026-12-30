# OGX-Mini 2026 — NeoPixel fork project status

**Status as of 30 December 2026** · **Version series:** v1.1.0-pre.2 candidate (v1.1.0-pre.1 published) · **Maintainer:** ChrisGPlugs

This is a living engineering record for the fork: what has shipped, what has been demonstrated on hardware, what remains experimental, and what should be investigated next. A successful compilation is not the same as hardware qualification. A successful diagnostic run is not proof that an intermittent fault has been eliminated.

## 1. Current position

The project has progressed from adding an external WS2812B to the Pico W into an independently versioned OGX-Mini fork with configurable status lighting, safer settings storage, improved Xbox Bluetooth compatibility, a companion WebApp and support for RP2040/ESP32 hybrid firmware installation.

The first independent prerelease has built and published successfully. DynaMight installer speed and lifecycle diagnostics have advanced on a separate development branch and are now consolidated into the pre.2 candidate. The remaining DynaMight Bluetooth investigation and the RP2350 USB-A wired-host investigation are **parked, not closed**. The redesigned WebApp controller tester, independent motor rumble testing and four-tab settings workspace are implemented on the WebApp branch; the ten-item hardware acceptance checklist passed on the DynaMight test setup on 30 December. Broader controller and board coverage remains outstanding.

### Repository and build baselines

| Component | Branch / revision | State |
| --- | --- | --- |
| Main firmware | [ChrisGPlugs-NeoPixel-PicoW](https://github.com/ChrisGPlugs/OGX-Mini-2026/tree/ChrisGPlugs-NeoPixel-PicoW), firmware baseline [`c688e34`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/c688e3496b2318393498249711f4046ab3c475f1) | v1.1.0-pre.1 published; [CI run 58](https://github.com/ChrisGPlugs/OGX-Mini-2026/actions/runs/52549969317) succeeded for all 15 board targets and release publishing |
| Hybrid development | [ChrisGPlugs-NeoPixel-HybridReboot](https://github.com/ChrisGPlugs/OGX-Mini-2026/tree/ChrisGPlugs-NeoPixel-HybridReboot), [`57aed18`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/57aed1812415222d9b16d1d86ad3cf4b73dde726) | Faster updater, auto reboot, DynaMight BLE lifecycle trace; [CI run 61](https://github.com/ChrisGPlugs/OGX-Mini-2026/actions/runs/52639570878) passed; hardware observations below |
| Earlier hybrid / wired development | ChrisGPlugs-NeoPixel-HybridInstaller, `dbe5dc4` | Historical experimental branch; not the public release baseline |
| Settings WebApp | [ChrisGPlugs-NeoPixel-Settings](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/tree/ChrisGPlugs-NeoPixel-Settings), [`7d68dfb`](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/commit/7d68dfb4e84d592872a2a6dd18de9d087736f6a6) | Four-tab workspace, positional controller tester, live axes, labels and timed two-motor rumble; 17 local tests passed, CI and deployment passed; ten-item DynaMight hardware acceptance passed 30 December |
| Upstream reference | [MegaCadeDev/OGX-Mini-2026](https://github.com/MegaCadeDev/OGX-Mini-2026), v1.0.0.13a lineage | Independent fork versioning; retain attribution and review future upstream changes selectively |

The revisions above identify published or tested development baselines, not subsequent documentation-only commits. The pre.2 candidate integrates the three hybrid development commits from the published firmware baseline while preserving main-branch documentation. It is not yet a published prerelease; all-board CI and focused acceptance are required.

[Published firmware releases](https://github.com/ChrisGPlugs/OGX-Mini-2026/releases) · [Live settings WebApp](https://chrisgplugs.github.io/OGX-Mini-2026-WebApp/)

## 2. Completed or validated work

### 2.1 RGB status indicator and persistent settings

- External WS2812B support on the Pico, Pico 2, Pico W and Pico 2 W (GP16 / physical pin 21); supported existing RGB-equipped boards use their established pins.
- Selectable colour, brightness, heartbeat enable, brightness and interval; reduced activity indication instead of continuous bright flashing.
- Colour selection by holding Back/Select + LB + RB for three seconds, releasing before another cycle. Palette: blue, green, red, cyan, magenta, yellow, white, off.
- USB WebApp configuration and temporary preview, capability detection for older firmware, explicit save and read-back.
- Versioned settings records and fork identity to detect incompatible layouts. Existing compatible settings survive power cycling and reinstalling the same firmware; migration and recovery are designed to avoid silently interpreting unrelated flash records as current settings.
- User demonstrated installation without flash nuke, mode retention, colour retention, and same-firmware reinstall retention. Early intermittent button-combo failures were investigated alongside Bluetooth and mode-switching faults; do not claim that every RGB-capable target or fixed output runtime has been hardware tested.

Reference: [RGB status LED guide](../Firmware/RP2040/docs/RGB_Status_LED.md). DynaMight uses the ESP32's RMT output rather than Pico GPIO16.

### 2.2 Xbox BLE connection and stability

**Original problem:** Xbox logo flashing despite apparent Bluetooth attachment, no input, controller-type switching failures, and intermittent loss of input during gameplay. Upstream v1.0.0.10a was a known working reference; v1.0.0.11a generally worked on Pico 2 W but was intermittent on Pico W; v1.0.0.13a failures could also occur on upstream firmware. Reinstalling earlier firmware and upgrading sometimes restored operation. Switching adapters could reproduce the problem. Flash nuke alone was not a reliable cure.

Key findings and retained work:

- [LiveReportMap `2b17aff`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/2b17afff266cff47b81de0c92a5053d763394508): reading the actual HID report map rather than seeding a descriptor restored the tested Xbox 1708 connection. Stability checks included repeated cross-adapter switching, controller battery removal, power cycling, flash nuke/reinstall and gameplay.
- The final targeted compatibility path for tested Xbox BLE PIDs `045e:0b20` (1708) and `045e:0b13` (1914) combines the live report map, earlier connection-parameter negotiation and legacy bonding handling. The bonding classification is used before VID/PID is known; do not interpret this as blanket qualification of all Xbox-compatible controllers or all transport modes.
- Backported safe teardown of controller timers and targeted PIO/DMA resource release from the improved fork, retaining the normal USB host configuration.
- [DMARelease `db1eca8`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/db1eca87dd82dbb6e613861468f92e09216f419e): Pico W and Pico 2 W passed normal inputs, ten consecutive mode switches, three WebApp entry/exit cycles, 20 minutes of gameplay with rumble enabled, post-game mode switching, three reconnects, persistence and cross-adapter switching three times. Pico 2 W diagnostic export was not marked tested in that specific checklist.
- Both Xbox 1708 and 1914 subsequently passed reported compatibility testing on the three main wireless platforms (Pico W, Pico 2 W, DynaMight). Pairing may legitimately be required when moving between distinct hosts. Earlier test-only clock, no-rumble and BT-only experiments were diagnostic controls, not the production solution.

**Scope caveat:** These successful tests took place across engineering revisions leading to the prerelease. They do not constitute a complete regression pass of every controller, output mode, hardware variant or the exact published binary.

### 2.3 Build, release and support tooling

- Single-board or ALL workflow selection; explicit prerelease publication from the main NeoPixel branch.
- All 15 targets compiled and the public prerelease publication job succeeded at `c688e34`. The first pre.2 candidate `3f7658e` also passed all 15 board builds ([CI run](https://github.com/ChrisGPlugs/OGX-Mini-2026/actions/runs/52767405352)); publication was skipped as intended. Hardware validation remains a smaller subset.
- Firmware revision and build variant embedded internally; commit ID included in artifact filenames and ZIPs; checksums supplied.
- Firmware rules, versioned settings/flash recovery, task timing, RGB state/pin tests and shared WebApp protocol contract checks.
- Exportable diagnostic JSON with board, version, build commit, uptime, reset information, controller identity, link type, report counters and relevant lifecycle events. ESP32 hybrid telemetry reports its own revision.
- Independent project README, version series and attribution; upstream support links and credit are distinct from this fork's support policy.

Reference: [prerelease notes](NEOPIXEL_PRERELEASE.md), [changelog](../CHANGELOG.md) and [support issue requirements](../Firmware/RP2040/docs/Support_Issue_Requirements.md).

### 2.4 Hybrid firmware installation

| Work | Evidence / status |
| --- | --- |
| RP2040 USB-to-UART ESP32 bridge | DynaMight V2.1: detected ESP32-D0WD-V3 with 4 MiB flash and verified access through `esptool` |
| Backup and recovery | Two full 4,194,304-byte original ESP32 reads produced identical SHA-256 values. Keep the original dumps privately; do not include controller bonds or raw flash dumps in public issues |
| Matched hybrid package | RP2040 UF2, combined ESP32 BIN and manual installer UF2. DynaMight hardware-tested; generic Bluepad32 hybrid package compiled, hardware not validated |
| Embedded updater | Same UF2 carries the ESP32 payload; validates target/image, skips matching payloads, verifies written image and supports manual recovery |
| Automatic DynaMight installer | Automatic first-boot programming, completion tracking and normal reboot with saved mode demonstrated in development. Approved for pre.2 candidate as the recommended DynaMight UF2; manual recovery retained. Generic Bluepad32 remains manual-only |
| Faster programming | [`da91004`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/da9100473dc59ca336f217cee4ae94f5dc8c2b58): 460800 baud negotiated with pre-erase 115200 fallback; observed programming time reduced from approximately 70 to 25 seconds. Retained in the pre.2 candidate |

**Hardware:** DynaMight BT V2.2 has a WS2812B footprint. V2.1 retrofit uses the proposed ESP32 GPIO4 data route, not the overlapping older power/RGB LED footprint. Verify actual PCB revision, routing, supply, ground, resistor and signal levels; do not infer V2.2 electrical compatibility from V2.1 testing alone. The LED is driven by the ESP32, so a retained LED colour during ESP32 programming is not reliable progress indication. USB CDC status is authoritative. Do not interrupt programming.

BlueRetro is a different firmware: do not use the Bluepad32 updater/payload for BlueRetro hardware. The downstream USB host is not enabled for the experimental DynaMight target.

References: [DynaMight board guide](../Firmware/RP2040/docs/DynaMight_DVD_Dongle.md), [hybrid package guide](../Firmware/RP2040/cmake/HYBRID_PACKAGES.md), [latest dev installer guide](https://github.com/ChrisGPlugs/OGX-Mini-2026/blob/57aed1812415222d9b16d1d86ad3cf4b73dde726/Firmware/RP2040/docs/Hybrid_Installer_Phase2.md).

## 3. Hardware validation summary

| Platform | Controllers / pathway | Assessment |
| --- | --- | --- |
| Pico W | Xbox 1708 and 1914, BLE; external NeoPixel | Primary validated platform. Historical mode-switching/input faults addressed; long-term regression coverage remains useful |
| Pico 2 W | Xbox 1708 and 1914, BLE | Primary validated platform; same combined Bluetooth fixes; DMARelease stress tests passed. External NeoPixel configuration supported; confirm full LED coverage on actual hardware |
| DynaMight BT V2.1 | Xbox 1708/1914 BLE, DualSense, NVIDIA Shield Classic | Core operation and hybrid programmer demonstrated. Intermittent reconnect/pairing investigations parked (section 4) |
| DynaMight BT V2.2 | Board-specific build and RGB pinout | Build support; exact physical V2.2 hardware qualification outstanding |
| RP2350-USB-A | Wired Xbox 1708/1914, DualShock 4, DualSense, PowerA `20d6:2006` | Initial connections can work, but repeated unplug/replug and Xbox mode switching are unreliable. Reset is the current workaround |
| Generic Bluepad32 RP2040/ESP32 | Matched firmware and manual updater | Compile-tested only |
| Remaining targets | Inherited support | All configured board targets compiled in the prerelease; not independently qualified on hardware |

## 4. Open investigations and decisions

### BT-01 — DynaMight Xbox reconnect after idle (parked)

**Observed on `da91004`:** adapter entered reduced NeoPixel heartbeat; Xbox 1914 logo flashed or became briefly static and then turned off. No controller input. Bluetooth security/pairing or re-encryption completed, but no subsequent PnP, live report map or HID-ready events were recorded. Both processors continued running. A normal power cycle restored 1914 connectivity without flash nuke or bond clearing.

The issue was seen before the Shield was introduced, so Classic/BLE crossover is **not a necessary trigger**. DynaMight's dim heartbeat after 60 seconds without a controller is an indicator state, not a change to ESP32 scan duty cycle.

**New diagnostic [`57aed18`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/57aed1812415222d9b16d1d86ad3cf4b73dde726):**
- Traces LE link, discovery request/duplicate guard, DIS return/completion, teardown and disconnection reason.
- Adds last ESP32 LE scan command and observed advertising reports/s (not direct measurement of radio duty cycle). Enlarges the ESP32 event ring from 16 to 64 entries.
- Fixes a separate stale diagnostic state when Classic disconnection supplies invalid handle `0xffff`.
- Does not change Xbox Bluetooth connection policy.

**Results 30 December:** working baseline reported matching RP2040 and ESP32 commit, 283-byte live HID report map and 911 input reports. Six-hour idle reconnect with Xbox 1914 passed. Shield-to-Xbox and Xbox-to-Shield crossover succeeded during further testing, with intermittent Shield pairing difficulties. New successful Xbox sessions consistently showed cleared DIS pending handle `ffff` when starting.

**Status:** Original failure not reproduced with new instrumentation. Stale runtime DIS/GATT state remains a hypothesis, not a confirmed root cause. Keep diagnostics, do not introduce a periodic reset or speculative security-policy change. If reproduced, export the report during the fault before rebooting and compare guard, query, completion and teardown events against the working baseline.

### BT-02 — NVIDIA Shield pairing / power behaviour (parked)

NVIDIA Controller v01.0 (`0955:7214`, Bluetooth Classic) is able to pair and deliver reports. It is difficult to keep switched off; repeated disconnections in the trace were caused at least in part by deliberate attempts to turn it off, not established spontaneous link failure.

Xbox-to-Shield initially failed until dongle reboot. On a subsequent failure, pairing the Shield to a phone and forgetting it on the phone allowed it to pair with the dongle **without rebooting the dongle**. This suggests a possible controller-side pairing/state interaction; it does not establish a root cause. Shield-to-Xbox succeeded with normal HID initialisation.

Treat this separately from BT-01. Next investigation should capture a failing Classic connection before the phone workaround and a successful recovery afterwards, adding Classic discovery/security diagnostics only if needed. Use one controller at a time. Confirm Shield-specific power and pairing procedure independently.

### BT-03 — Invalid Classic ready callback (parked)

One diagnostic sequence on `57aed18` showed:

```text
ESP32 disconnected h=ffff 0955:7214
ESP32 ready h=ffff 0000:0000
```

This is different from the stale display bug already corrected in the lifecycle build. It suggests a ready callback may arrive after teardown/invalidation during rapid disconnection. No recurrence observed in the next report. Investigate Bluepad32 callback ordering and device lifetime if reproducible; do not treat the trace alone as proof of use-after-free.

### USB-01 — RP2350-USB-A repeated wired reconnection (parked)

- The instability was observed on both previous/unmodified upstream firmware and the fork; it is not established as a new NeoPixel regression.
- First connection and at least one reconnect can work, but repeated reconnects are intermittent. Waiting about ten seconds sometimes helps; immediate replug can fail.
- Xbox 1708/1914 can lose connection following controller-type changes, requiring adapter reset. PS4/PS5 generally connect and switch modes but repeated reconnects also fail.
- PowerA wired `20d6:2006` enumerates as vendor-specific Xbox GIP with Linux `xpad` and works directly on the PC. On the adapter it initially remained unlit, later connected and accepted input during recovery experiments, but reliability is not established. Same USB cable worked on a battery-less Xbox 1708.
- PIOHostRecovery and subsequent transaction tracing ([`87ab9b5`](https://github.com/ChrisGPlugs/OGX-Mini-2026/commit/87ab9b57da2f8617908fa540f937938b45592a37)) did not establish a durable resolution. Experimental recovery changes were excluded from the public prerelease. The targeted Pico W/Pico 2 W DMA resource-release fix is a separate validated change.

**Current workaround:** reconnect the controller, allow time to enumerate and press the adapter reset button if needed. Revisit with baseline/fault JSON from unmodified and diagnostic firmware, USB mount/unmount events, PIO host teardown, endpoint lifecycle and fixed hardware/cable combinations. Avoid repeatedly adding recovery mechanisms without establishing what failed.

## 5. Planned work / open items

| ID | Item | State / acceptance criteria |
| --- | --- | --- |
| WEB-01 | Redesign live controller tester | **Implemented in [`3f8c1ac`](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/commit/3f8c1acf933745e2e5481b860bda3ca55e13d77b); DynaMight hardware acceptance passed 30 December.** D-pad cross, face-button diamond, bumpers/analogue triggers, stick X/Y position and clicks, system and mapped Misc controls; selectable Xbox/PlayStation/Nintendo labels or Auto based on the last USB diagnostics report, generic fallback. Existing telemetry, observation count and battery/diagnostics retained. All 12 local Node tests passed. Local browser smoke test was blocked by missing Chromium executable; the user subsequently confirmed the rendered desktop layout and live buttons, sticks and triggers on the connected DynaMight. Mobile and broader controller coverage remain outstanding. Automation: [WebApp run 8](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/actions/runs/52748780456). Extra physical buttons beyond the mapped report are not yet exposed; no firmware change. |
| WEB-02 | Battery and controller identity regression | Current tester/battery integration exists. DynaMight identifies Xbox 1914 correctly; battery not reported in the 30 December diagnostic. Verify real battery reports versus unavailable values on BLE, Classic and hybrid paths; verify controller identity and button tester for Xbox, PS4/PS5 and Shield. Do not invent battery percentage or device names where unavailable |
| WEB-03 | Independent motor rumble testing | **Implemented in [`0feb96c`](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/commit/0feb96c9ab275d618b28141627a8cf5357956301); DynaMight hardware acceptance passed 30 December.** Uses inherited USB SET_GP_OUT 0x81 with independent strength, 0.5–2 s pulses and Stop. Neutral acknowledgement probe on first deliberate test; firmware owns stop deadline. Restricted to single-player USB adapters because inherited firmware uses a shared timeout/current serviced slot. ACK means accepted, not movement. No firmware or settings changes. 15 local tests passed. Left/right/both, automatic stop and explicit Stop all passed on the DynaMight test setup. Repeat with Sony pads and other supported boards as broader regression coverage. [WebApp run 9](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/actions/runs/52750157915) |
| WEB-04 | Organise settings into tabs | **Implemented in [`7d68dfb`](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/commit/7d68dfb4e84d592872a2a6dd18de9d087736f6a6); DynaMight hardware acceptance passed 30 December.** Adapter, Profile, Testing and Diagnostics tabs; shared connection header and Save profile & mode; existing controls remain mounted, no transport or firmware changes beyond passing the connection label, no diagnostic polling. Keyboard navigation and all original control IDs preserved. 17 local Node tests passed. User confirmed desktop layout, preservation of observed buttons across tabs, saving NeoPixel and profile settings, and diagnostic JSON export. Bluetooth remains limited to supported functions. [WebApp run](https://github.com/ChrisGPlugs/OGX-Mini-2026-WebApp/actions/runs/52759816190). |
| REL-01 | Consolidate successful hybrid development changes | **Source consolidation complete in pre.2 candidate.** Retained the three reviewed hybrid commits, updater speed/verification/reboot and lifecycle diagnostics. Candidate packages build and check both the fresh automatic marker (DynaMight only) and manual UF2 without marker (DynaMight and generic Bluepad32). Automatic DynaMight is the maintainer-approved default installation; targeted hardware regression passed on `a42e10d`. |
| REL-02 | Candidate CI and hardware regression | First pre.2 candidate `3f7658e` passed all 15 builds. DynaMight automatic install, both commit IDs, ordinary mode switches/input, three cold boots without rewriting and other settings passed; end-to-end installation ~40 seconds. Saved WebApp mode reverted to Xbox Original after a firmware update. Identical firmware reinstall writes again (non-blocking, likely mutable ESP32 flash content in the verified region). The subsequent mode-ownership candidate `a42e10d` passed all 15 builds ([CI run](https://github.com/ChrisGPlugs/OGX-Mini-2026/actions/runs/52781919207)) and all eight DynaMight acceptance checks; final Pico W / Pico 2 W regression remains pending. |
| HYB-01 | DynaMight stored output mode ownership | Targeted candidate fix: RP2040 is the sole persisted output-mode owner; ignore old periodic ESP32 SET_DRIVER, accept only explicit controller combo or Bluetooth settings request, return actual mode via a read-only query. Preserve legacy generic Bluepad32. **PASS on `a42e10d`**: retained WebApp on update, Xbox Original/XInput/PS3 combos, USB WebApp mode selection, power cycle, reinstall retention, normal inputs and rumble. Bluetooth WebApp mode selection was not separately tested; broader coverage remains open. |
| REL-03 | Release notes and publication | Candidate version/changelog/README/known limitations updated. Simplified public packaging implemented: 15 board UF2s, one optional hybrid recovery ZIP, one checksum manifest; packaging fixture tests and all-board CI required. See [final regression checklist](RELEASE_REGRESSION.md). Publication remains opt-in after acceptance. |
| HW-01 | Generic hybrid hardware acceptance | Verify board pinout, matched payload, bridge/backup/recovery, manual confirmation, flash verification, reboot, cold boot/no rewrite and same-image skip on physical hardware |
| HW-02 | Additional controller coverage | PS4, PS5, Nintendo/Wiimote and Shield where applicable; test inputs, rumble where supported, mode changes and reconnection. Record exact model/transport/output rather than claiming blanket support |
| HW-03 | Additional RGB and board coverage | Test actual DynaMight V2.2, Pico 2 W external NeoPixel, other RGB-equipped boards, specialized Wii/GPIO output and multi-controller configurations |
| BT-01–03 | DynaMight idle reconnect / Shield / callback issues | Parked; resume if reproducible or when focusing on Bluetooth again |
| USB-01 | RP2350-USB-A wired host | Parked; current reset workaround documented; no speculative merge |

### WebApp acceptance — 30 December 2026

WebApp `7d68dfb`; DynaMight DVD Dongle test setup with matching RP2040/ESP32 firmware `57aed18` (Xbox Series 1914 identified in the accompanying screenshots and diagnostic). User marked all ten acceptance checks passed:

- [x] Buttons, sticks and triggers register correctly.
- [x] Observed button states survive tab switches.
- [x] Left motor test.
- [x] Right motor test.
- [x] Both motors together.
- [x] Automatic rumble stop at the selected duration.
- [x] Explicit Stop during rumble.
- [x] NeoPixel settings can be changed and saved.
- [x] Profile changes can be saved.
- [x] Diagnostic JSON export.

The WebApp passes this prerelease acceptance checklist. This is not a claim of validation on every controller, board or transport; battery telemetry, older firmware compatibility and wider regression coverage remain open. GitHub Actions tests and Pages deployment succeeded.

## 6. Regression and release checklist

The focused final candidate checklist is in [RELEASE_REGRESSION.md](RELEASE_REGRESSION.md).

For each new firmware candidate, record the exact commit, variant and board. Prefer installing without flash nuke unless intentionally testing migration/recovery.

- [ ] CI rules, host tests, protocol contract, selected board builds; all 15 builds before publication.
- [ ] Pico W and Pico 2 W: 1708/1914 connect, static logo, buttons/sticks/triggers, ten mode switches, WebApp entry/exit, 20-minute rumble-enabled game and post-game switching, repeated disconnect/reconnect, cross-adapter switching.
- [ ] Settings: colour/mode persistence after power cycle and compatible reinstall; verify button combo and WebApp configuration.
- [ ] DynaMight: matched RP2040/ESP32 build identity, verified updater, saved output mode after reboot, repeated normal boot, recovery bridge, controller operation. Identical-image reinstall optimisation is non-blocking; a deliberately reloaded UF2 may write again.
- [ ] WebApp: tab navigation and unsaved control state, live input, labels, battery availability, controller identity, independent rumble and diagnostic export, compatibility with older firmware.
- [ ] Publish exact artifact revision/checksums and describe remaining limitations.
- [ ] Record current hardware results and reopen/close findings based on evidence, not elapsed time without a reported problem.

For failure reports, include the board and PCB revision, controller model and VID/PID, wired/Classic/BLE transport, output mode, firmware commit(s), time since boot, steps and recovery action. Capture the WebApp JSON **before resetting** whenever possible. Review and redact identifying data before posting publicly. No need to publish raw ESP32 flash backups, serial numbers or Bluetooth keys.

## 7. Acknowledgements

The fork builds on [wiredopposite's OGX-Mini](https://github.com/wiredopposite/OGX-Mini) and [MegaCadeDev's OGX-Mini 2026](https://github.com/MegaCadeDev/OGX-Mini-2026). Thanks to [DynaMight1124](https://github.com/DynaMight1124/OGX-Mini) for the PCB work and [felipearmat](https://github.com/felipearmat/OGX-Mini-improved) for improvements and source-level inspiration, and to Bluepad32, BTstack, Pico SDK, TinyUSB, PIO USB, Espressif ESP Serial Flasher and the other dependency projects. Hardware testing and project direction by ChrisGPlugs; engineering research, diagnostics, documentation and development assisted by ChatGPT.

---

This document records the status at the date above. Update it as tests are completed, development branches are integrated and investigations are resumed or resolved. Use the source, release notes and individual hardware guides for installation instructions.
