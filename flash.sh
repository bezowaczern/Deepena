#!/usr/bin/env bash
# Linux and macOS, including Bash 3.2. Application update only.
set -euo pipefail
cd "$(dirname "$0")"
fail() { printf '%s\n' "$*" >&2; exit 1; }
case "${1:-}" in -h|--help) echo 'bash flash.sh [serial-port]'; exit 0;; esac
[ "$#" -le 1 ] || fail 'Expected one serial port.'
app=dp666/firmware.bin
if [ ! -d dp666 ]; then app=.pio/build/dp666/firmware.bin; fi
[ -s "$app" ] || fail 'Missing firmware.bin. Extract the complete release first.'
[ "$(wc -c < "$app")" -le 3866624 ] || fail 'Image too large for the application partition.'
if command -v esptool >/dev/null; then tool=esptool
elif command -v esptool.py >/dev/null; then tool=esptool.py
else fail 'Install esptool 4 or 5 first. See README.md.'; fi
version=$("$tool" version)
case "$version" in
  *" v5."*) reset=no-reset; writecmd=write-flash ;;
  *" v4."*) reset=no_reset; writecmd=write_flash ;;
  *) fail 'Expected esptool 4 or 5.' ;;
esac
shopt -s nullglob
case "$(uname -s)" in
  Darwin) ports=(/dev/cu.usbserial* /dev/cu.wchusbserial* /dev/cu.SLAB_USBtoUART* /dev/cu.usbmodem* /dev/cu.CH34*) ;;
  Linux) ports=(/dev/ttyUSB* /dev/ttyACM*) ;;
  *) fail 'Use flash.bat on Windows.' ;;
esac
echo 'Deepena · ESP32 · app only at 0x10000 · 921600 baud · no backup or partition check'
if [ "$#" = 1 ]; then
  port=$1
else
  [ "${#ports[@]}" -gt 0 ] || fail 'No serial ports detected. Connect USB and enter BOOT mode.'
  echo 'Select the radio port to flash immediately. Ctrl+C cancels.'
  port=
  select port in "${ports[@]}"; do [ -n "$port" ] && break; done
fi
[[ "$port" == /dev/* && -c "$port" && -w "$port" ]] || fail 'Invalid or inaccessible serial port.'
"$tool" --chip esp32 --port "$port" --baud 921600 --before "$reset" --after "$reset" "$writecmd" 0x10000 "$app"
echo 'Flash complete. Power cycle the radio without BOOT.'
