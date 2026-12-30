# v1.1.0-pre.2 — final release regression

Record the exact candidate commit shown in the WebApp, controller model(s), and
PASS, FAIL, N/A or UNTESTED. Use the single recommended board UF2 from the
candidate's assembled release-package Actions artifact. Install without a flash
nuke unless specifically testing recovery. For failures, export a diagnostic
JSON before resetting whenever possible.

## Pico W

- [ ] Install the candidate UF2 without a flash nuke; confirm version and commit in WebApp.
- [ ] Pair/connect Xbox 1708 and 1914 separately; static logo and normal buttons/sticks/triggers for each.
- [ ] Switch Xbox Original, XInput and PS3 ten times total; verify input after each.
- [ ] Enter and exit WebApp mode three times; verify controller tester, both rumble motors and stop.
- [ ] Change the NeoPixel colour (button combo and WebApp); save brightness and profile settings.
- [ ] Power-cycle; verify selected mode, colour and profile are retained.
- [ ] Play for at least 20 minutes with rumble enabled; immediately test input and mode switching.
- [ ] Disconnect/reconnect three times without unexpected reboot or loss of input.
- [ ] Export diagnostic JSON.

## Pico 2 W

- [ ] Install the candidate UF2 without a flash nuke; confirm version and commit in WebApp.
- [ ] Pair/connect Xbox 1708 and 1914 separately; static logo and normal buttons/sticks/triggers for each.
- [ ] Switch Xbox Original, XInput and PS3 ten times total; verify input after each.
- [ ] Enter and exit WebApp mode three times; verify controller tester, both rumble motors and stop.
- [ ] Change the NeoPixel colour (button combo and WebApp) and save brightness if fitted; otherwise mark LED test N/A. Save profile settings.
- [ ] Power-cycle; verify selected mode, colour (if fitted) and profile are retained.
- [ ] Play for at least 20 minutes with rumble enabled; immediately test input and mode switching.
- [ ] Disconnect/reconnect three times without unexpected reboot or loss of input.
- [ ] Export diagnostic JSON.

## Cross-adapter

- [ ] Switch the Xbox controller between Pico W and Pico 2 W three times, one adapter powered at a time. Re-pair if needed; verify static logo and functional input each time.

## DynaMight final packaging smoke test

The substantive mode-ownership fix passed all eight hardware checks on
`a42e10d`, including installation in WebApp mode, preservation of mode after
reinstallation and normal controller input/rumble. The first pre.2 candidate
`3f7658e` passed automatic installation (~40 seconds end-to-end) and normal boots
without repeated programming. The packaging-only follow-up does not change
firmware source, but confirm the exact final candidate artifact is correct:

- [ ] Install only the recommended DynaMight AutoHybridInstaller UF2 with MODESEL released.
- [ ] Confirm both processor commits match the candidate, automatic reboot retains selected mode, normal input/rumble works and no update occurs on a subsequent normal power cycle.

Identical-UF2 reinstall may reprogram ESP32 runtime-modified flash and is not a
blocker. Generic hybrid and additional board/controller validation remain
limited; see PROJECT_STATUS.md for known issues.

## Build / publication gate

- [ ] All 15 board jobs and firmware rules pass.
- [ ] Assemble simplified release package job passes (15 UF2s, one recovery ZIP, one SHA256SUMS.txt).
- [ ] Record hardware regression results and review outstanding limitations.
- [ ] Publish only by explicit release request after acceptance.
