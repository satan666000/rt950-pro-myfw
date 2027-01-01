# Custom RT-950 Pro firmware

Derived from [Hertzz58/Radtel-RT950-Pro-Firmware](https://github.com/Hertzz58/Radtel-RT950-Pro-Firmware) (GPLv3).
Distribution must keep GPLv3 and publish source.

Changes vs. base:
- `include/branding.h`: name/tagline/version (shown on boot splash, drawn from text).
- RX range widened to start at 108 MHz (airband).
- TX unlocked across 137–174, 220–260, 300–390 and 400–520 MHz (`calibration_tx_allowed`), ignoring CPS/cal limits. Still blocked: 108–137 (aeronautical), 242.9–243.1 and 406.0–406.1 (distress). You are responsible for transmitting only where your licence allows; out-of-band TX is unfiltered by the PA and may emit spurious signals.
- Satellite presets (ISS voice/SSTV/APRS, SO-50, AO-91, NOAA APT) are available under **Menu → Satellites**. Choose a preset, then adjust **Doppler** in 500 Hz steps (RX and TX shift in opposite directions). SO-50's 74.4 Hz activation burst is not implemented. Preset uplinks configure a TX offset; verify frequency, tone, band allocation, and licence before transmitting.

Already in base: zones/channels, scanner, spectrum, FM broadcast, APRS, power saving.

Build: `make` (needs arm-none-eabi-gcc). Flash:
`python tools/firmware_upload.py upload COMx build/rt950-custom.BTF -v`
Always keep the OEM `.BTF` in `binary/` to restore. Untested on hardware.

OEM firmware (binary/) is not included: download it from Radtel to keep a restore image.
Prebuilt firmware: see Releases (rt950-custom.BTF).
