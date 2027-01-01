# Browser CPS

`tools/rt950-cps.html` is a dependency-free browser app for installing `.BTF`
firmware and editing the custom firmware's channels, zone names and membership,
and seven satellite presets.

## Start

1. Build the release image with `make btf`.
2. From the repository root, run `python3 -m http.server 8000`.
3. Open `http://localhost:8000/tools/rt950-cps.html` in desktop Chrome or Edge.
4. Connect the RT-950 Pro programming cable and select its serial port in the page.

Web Serial is available only in supported browsers and secure contexts such as
`localhost` or HTTPS. Configuration editing uses the framed CPS protocol in
`src/app/cps.c`; it is not compatible with the legacy raw/XOR protocol in
`tools/cps_flash.py`. Firmware updates use the OEM bootloader protocol and a
model-matching `.BTF` file.

## Supported configuration

- **Channels:** 990 records, 32 bytes each. The editor preserves the rest of a
  4 KB flash sector when saving or deleting a channel, and can assign each
  memory to one of ten zones or leave it unassigned.
- **Zones:** ten 12-character names plus a CRC-protected channel membership
  table in the reserved sector at `0x1FE000`. The radio's Zone menu selects a
  zone or all channels; memory scanning respects the selected zone per VFO.
- **Satellite presets:** seven editable entries loaded by the firmware at
  startup. After writing the table, restart the radio. The SO-50 74.4 Hz
  activation burst is not implemented.

The CPS firmware accepts reads, writes, and erases only within channel memory,
the zone-name sector, the zone-membership sector, and the reserved
satellite-config sector. Calibration flash and other firmware data are not
writable through this CPS interface. Writes are read-modify-erased, rewritten,
and read back for verification.

The browser can export channel, zone-name, zone-membership, and satellite data
as a JSON backup.
The bootloader cannot read back firmware; obtain and keep the official OEM
`.BTF` separately before updating. Out-of-band transmit remains subject to
local regulations and licensing.
