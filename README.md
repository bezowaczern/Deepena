# Deepena 1.0.0

Receiver firmware by Dominika SQ5NO for the Deepelec DP-666 and compatible ESP32 + TEF6686 radios. Based on [PE5PVB v3.0.0](https://github.com/PE5PVB/TEF6686_ESP32). English is the default. Polish is available on the radio and in the web panel.

[Download a release](https://github.com/bezowaczern/Deepena/releases) · [Polska instrukcja](docs/Deepena.md) · [GPLv3](LICENSE)

## Features

- LW, MW, HF, FM/OIRT, air band and 2 m reception, depending on receiver hardware.
- AM, SAM, SSB, CW, NFM and WFM. On V102/V205, NFM filters cover 3, 4, 6, 8, 10, 12.5 and 15 kHz. SAM shares all 14 AM widths.
- CW, PSK31, RTTY, FT8, FT4 and FT2 decoding, DXCC, grid distance and bearing, spot map and optional PSK Reporter.
- Two VFOs, 99 memories, RF spectrum, noise reduction, adjustable squelch and RDS statistics with AF and MPX.
- Searchable EiBi and Aoki schedules, Wi-Fi profiles, NTP/RDS clock, browser control, XDR-GTK and FM-DX Webserver support.
- Touch or physical controls, on-radio help and four display themes — Dark, Light, AMOLED and Trans.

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

Use the **Deepena-1.0.0.zip** release asset on a classic 4 MB ESP32 with the PE5PVB 3.0.0 DP-666 partition layout. The application must start at `0x10000` and have size `0x3B0000`. These scripts only update the application. They do not migrate older layouts, check partitions or create backups.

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

Hold **MODE** for the menu. Turn the main dial to highlight an item, press **MODE** to select, **BAND** to go back or **BW** to return home. Choose **Help** for shortcuts. Use **System → Hardware** to set the theme, display orientation, touch, dial direction, button layout and squelch input.

The default SQ input is the menu. Select **POT 35** for an existing analog control on GPIO35 or **A35 B33** only for an existing quadrature encoder wired to those pins. The latter disables touch because GPIO33 is shared. The build uses the pin assignments in [pins.h](src/pins.h).

Under **System → Wi-Fi / WWW**, configure Wi-Fi and read the IP address and PIN. Open the IP address over HTTP on a trusted local network. Return the radio to its home screen to allow remote control.

Build from source with `pio run -e dp666`. Third-party notices are in [docs](docs/) and [src/ftx](src/ftx/).
