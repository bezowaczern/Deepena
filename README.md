# Deepena 2.0.0

Receiver firmware by Dominika SQ5NO for the Deepelec DP-666 and compatible ESP32 + TEF6686 radios. Based on [PE5PVB v3.0.0](https://github.com/PE5PVB/TEF6686_ESP32). English is the default. Polish is available on the radio and in the web panel.

[Download a release](https://github.com/bezowaczern/Deepena/releases) · [Polska instrukcja](docs/Deepena.md) · [Changelog](CHANGELOG.md) · [GPLv3](LICENSE)

## Frequency offset

Use **Menu → Tuning → Freq. offset** in SAM, SSB, CW or digital modes. The detector correction ranges from −1000 to +1000 Hz, with separate values for LW/MW/SW and AIR/VHF. Select **Save... → Confirm** to apply and store it. Back exits the editor without saving.

## Waterfall

![DP-666 at 15.35000 MHz in SAM with a 6 kHz filter and the 17 kHz I/Q waterfall](docs/screens/dp666-waterfall.png)

*Display preview rendered by the firmware using seven repeated I/Q blocks recorded on a DP-666 at 15.350 MHz.*

Tap the strip between the meter and bottom controls to toggle the 47-row waterfall. Retuning preserves completed rows relative to the VFO. Acquisition statistics remain in the web panel.

**Experimental V102 DSP capture on LW, MW and SW.** Select SAM, a 6 kHz filter, **Menu → I/Q span → AUTO** and **Menu → Waterfall**. In the web panel open **FT → I/Q**. Look for **DSP IQ 17000 Hz**. Use **DSP · 152 I/Q** to export one burst. In SAM, USB and LSB, AUTO requests a 17 kHz IF. Manual 6, 10 and 17 kHz spans widen the IF only when needed. A 36-tap audio FIR runs after demodulation when the IF is widened. With SAM 6 kHz and AUTO look for **FIR 3000 Hz**. This confirms execution of the DSP tail. Verify the audible response on the receiver. **FIR FAIL** requests the normal IF on verification failure. Nearby signals can affect AGC and opposite-sideband rejection. Disable the waterfall or select a span up to 3 kHz to restore the usual IF.

Each row uses 152 consecutive phase/amplitude pairs in tuner RAM. The ESP32 reads two pairs per transaction after capture stops. The display leaves gaps between bursts. The reported DSP rate is inferred from the oscillator. The effective transfer rate includes gaps. A timing or data failure can trigger **DSP fallback**. Toggle the waterfall to retry. Verify audio and tuning on a physical V102 before prolonged use.

V205, VHF and close zoom in USB/LSB retain the individual I²C read path. Its AUTO span uses the slower measured cadence with a 40 Hz margin at each edge. This path compares alternating windows to attenuate aliases. Wide SAM outside the V102 DSP path uses narrow filtered I/Q. Aliasing may remain in either path.

## I/Q snapshots

With a V102 or V205 tuner, select USB or LSB, stay on the radio home screen and open **FT → I/Q** in the web panel. Start with **400 kHz**. Each request attempts 256 pre-demodulation amplitude/phase snapshots. **Download CSV** saves the original words, elapsed host time and estimated I/Q. The optional 1 MHz bus test is temporary. For offline analysis run `python3 tools/check_iq.py deepena-iq.csv`.

The detector readings are irregular and may alias. The CSV diagnostic runs separately from the live display. See [the test procedure](docs/Deepena.md#test-iq).

## Features

- LW, MW, HF, FM/OIRT, air band and 2 m reception, depending on receiver hardware.
- AM, SAM, SSB, CW, NFM and WFM. On V102/V205, NFM filters cover 3, 4, 6, 8, 10, 12.5 and 15 kHz. SAM shares all 14 AM widths.
- CW, PSK31, RTTY, FT8, FT4 and FT2 decoding, DXCC, grid distance and bearing, spot map and optional PSK Reporter.
- Two VFOs, 99 memories, RF spectrum, noise reduction, adjustable squelch and RDS statistics with AF and MPX.
- Searchable EiBi and Aoki schedules, Wi-Fi profiles, NTP/RDS clock, browser control, XDR-GTK and FM-DX Webserver support.
- Touch or physical controls, on-radio help and four display themes — Dark, Light, AMOLED and Trans.
- Mode-specific tuning steps on the radio and web panel, a movable 151-point RF scan and an I/Q waterfall on supported modes.

## Spectrum and waterfall

Hold **BW** or tap the step value to select a tuning step. **Auto** follows the receiver's channel grid. The manual selection is held in RAM for each VFO.

Open **Menu → Spectrum**. Turn past the edge of the graph to pan or tap either end of the frequency scale. **BW** changes spacing. Hold **BW** to find the strongest measured point. **MODE** stops or starts a scan. Hold **MODE** to tune at the cursor. **BAND** exits.

CW, PSK31 and RTTY use the narrow filtered I/Q display on V102/V205. The waterfall is hidden in modes without I/Q, including FT. The separate RF spectrum scan temporarily interrupts reception and decoding.

## Radio display

These 320 × 240 previews use the firmware’s display code and fonts with sample data.

| FM reception and RadioText | FT8 spots · AMOLED theme |
| --- | --- |
| ![FM receiver tuned to 98.70000 MHz with PI and RadioText](docs/screens/dp666-fm.png) | ![FT8 messages with signal levels, timing and countries](docs/screens/dp666-ft8.png) |
| **RF spectrum** | **Hardware settings · Trans theme** |
| ![FM spectrum with the cursor at 98.7 MHz](docs/screens/dp666-spectrum.png) | ![Display, encoder, button and squelch settings](docs/screens/dp666-hardware.png) |

## Web panel

Sample data. Select an image for full size.

| Sign in | Receiver |
| --- | --- |
| [![Sign in](docs/screens/login.png)](docs/screens/login.png) | [![Receiver](docs/screens/radio.png)](docs/screens/radio.png) |
| **RDS** | **Digital signals** |
| [![RDS](docs/screens/rds.png)](docs/screens/rds.png) | [![FT8](docs/screens/ft8.png)](docs/screens/ft8.png) |

## Flash the firmware

Use the **Deepena-2.0.0.zip** package on a classic 4 MB ESP32 with the PE5PVB 3.0.0 DP-666 partition layout. The application must start at `0x10000` and have size `0x3B0000`. These scripts only update the application. They do not migrate older layouts, check partitions or create backups.

1. Extract the complete ZIP. Close serial applications and connect the charged radio by USB.
2. On the DP-666, turn on the main switch, hold **ESP32 BOOT**, press **POWER**, then release **BOOT**.
3. Install esptool 4 or 5 and run the launcher from the extracted directory.

| System | Install | Run |
| --- | --- | --- |
| Windows with Python 3 | `py -3 -m pip install "esptool>=4,<6"` | Open `flash.bat` |
| macOS | `brew install esptool` | `bash flash_mac.sh` |
| Linux with pipx | `pipx install "esptool>=4,<6"` | `bash flash.sh` |

4. **Selecting the serial port immediately starts flashing at 921600 baud.** Keep USB connected until completion. Restart without holding BOOT.

## First use

Hold **MODE** for the menu. Turn the main dial to highlight an item, press **MODE** to select, **BAND** to go back or **BW** to return home. Choose **Menu → Help** for shortcuts. Change the theme directly in **Menu**. Use **System → Hardware** to set display orientation, touch, dial direction, button layout and squelch input.

The default SQ input is the menu. Select **POT 35** for an existing analog control on GPIO35 or **A35 B33** only for an existing quadrature encoder wired to those pins. The latter disables touch because GPIO33 is shared. The build uses the pin assignments in [pins.h](src/pins.h).

Under **System → Wi-Fi / WWW**, configure Wi-Fi and read the IP address and PIN. Open the IP address over HTTP on a trusted local network. Return the radio to its home screen to allow remote control.

Build from source with `pio run -e dp666`. Third-party notices are in [docs](docs/) and [src/ftx](src/ftx/).
