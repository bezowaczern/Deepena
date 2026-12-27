#!/usr/bin/env bash
# No serial hardware. Mock esptool accepts only version and one app write.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
export HOME="$tmp" PATH="$tmp:$PATH"
mkdir "$tmp/dp666"
printf 'mock' > "$tmp/dp666/firmware.bin"
cp flash_mac.sh "$tmp/"
sed 's@ports=(/dev/[^)]*)@ports=(/dev/null)@g' flash.sh > "$tmp/flash.sh"
cd "$tmp"
cat > esptool <<'MOCK'
#!/usr/bin/env bash
set -eu
if [ "$*" = version ]; then echo "esptool v$major.1.0"; exit 0; fi
echo "$*" >> "$HOME/trace"
exit "${mock_status:-0}"
MOCK
chmod +x esptool
export major=5
if echo 2 | bash flash_mac.sh; then exit 1; fi
test ! -f trace
for major in 4 5; do
  : > trace
  echo 1 | bash flash_mac.sh
  if [ "$major" = 4 ]; then reset=no_reset; cmd=write_flash
  else reset=no-reset; cmd=write-flash; fi
  test "$(cat trace)" = "--chip esp32 --port /dev/null --baud 921600 --before $reset --after $reset $cmd 0x10000 dp666/firmware.bin"
done
if mock_status=2 bash flash_mac.sh /dev/null </dev/null > failure.log; then exit 1; fi
if grep -q 'Flash complete' failure.log; then exit 1; fi
echo 'Flash simulation passed'
