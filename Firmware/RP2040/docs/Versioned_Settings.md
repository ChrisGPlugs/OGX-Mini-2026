# Versioned settings — diagnostic branch

This is a firmware-only diagnostic stage. The existing NeoPixel branch is unchanged.
Current settings are stored in two 16 KiB banks with a common 256-byte header:
magic OGX1, schema 1, generation, project name, a stable fork UUID, a hash of
the canonical repository name, firmware version, commit SHA (with a dirty
suffix for modified tracked local files), per-record lengths and CRC-32 for
both header and payload. Version/build fields identify the last writer, not
necessarily the currently booted firmware. New builds of the same lineage
and schema remain compatible. The UUID is not an authentication mechanism;
forks should assign their own UUID via OGXM_SETTINGS_FORK_ID; CI uses
GITHUB_REPOSITORY and local builds use the GitHub origin or the explicit
OGXM_SETTINGS_REPOSITORY. Source archives should set the repository explicitly.

## Flash layout

Offsets from the end of the configured flash:

| Region | Offset | Size |
| --- | --- | --- |
| Settings A | -48 KiB | 16 KiB |
| Settings B | -32 KiB | 16 KiB |
| Historical NVS (read-only / untouched) | -16 KiB | 16 KiB |
| SDK Bluetooth TLV (inside historical NVS region) | -8 KiB | 8 KiB |

The formerly shared last 8 KiB remain reserved for Bluetooth pairing.
The firmware is checked against the new boundary after linking and before
settings access. The settings code never erases the historical area.
Old firmware may still overwrite Bluetooth TLV; do not downgrade without
a backup. Flash erase tools will of course erase all these regions.

## Boot and upgrade

A fresh bank starts with defaults; old unversioned settings are not trusted
or imported automatically. They remain in place except for any independent
Bluetooth TLV writes. A valid foreign lineage or incompatible schema, or
two unusable nonempty banks, causes read-only defaults and a boot log.
A valid matching bank survives incomplete writes to its other bank (unless an
unrecognised header requires conservative read-only operation). Each record
write commits a full alternate bank, programming the header last; a series
of record writes is not one transaction. Identical record writes are skipped.
The design trades flash wear / write latency for integrity; endurance and
timing must be checked on representative hardware before release.

Use the branch artifacts only for diagnostic testing. Start with fresh
settings, pair the controller if needed, save an LED colour, reboot, confirm
the setting persists, and repeat with a second colour. Test switching modes
and reconnecting as a separate next phase. Do not erase or flash-nuke a board
with potentially valuable settings without a backup.

Not yet implemented: explicit legacy import, explicit foreign/corrupt
settings reset, webapp display of current firmware and stored metadata,
migration of future schemas. No claim is made that this fixes Bluetooth
or mode switching. Host tests cover record format, CRC and identities, not
the physical flash controller, lockout timing or interrupted power.
