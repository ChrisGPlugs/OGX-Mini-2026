# Hybrid Bluetooth diagnostics (DynaMight)
The ESP32 publishes versioned 32-byte write-only frames (packet ID 5) at a
low rate, independent of gamepad changes. The existing 32-byte pad and
8-byte response wire formats are unchanged. Older peers ignore the new ID.
The ESP32 diagnostic queue refuses new telemetry when full. The RP2040
queues frames from the I2C IRQ and formats them on Core0.

The WebApp report includes an esp32 object (firmware, full Git SHA,
reset reason code, uptime and current connection state), plus a controller
entry sourced from the ESP32 while link-connected or ready. The report
counter comes from Bluepad32's raw input hook, not deduplicated gamepad
state; battery is omitted if not reported. Missing link, loss, RSSI and
timing metrics are not fabricated. Recent Bluetooth security, HID report
map, command and PnP events are forwarded to the existing RP2040 event ring.
Events are best-effort; bursts or bus congestion may drop trace records.
A 2.5-second freshness limit suppresses stale controller entries.

For regression tests, verify PS5 identity/input/battery where reported, Xbox 1708/1914 pairing and HID events, and that the controller list clears after disconnect. The matched installer includes both firmware images; public packages use manual confirmation. Diagnostic exports are best-effort and should be reviewed before sharing.
