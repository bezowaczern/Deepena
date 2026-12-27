#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for f in src/ftx/*.c; do
  cc -fsanitize=address,undefined -g -c "$f" -o "$out/$(basename "$f").o"
done
c++ -std=c++14 -fsanitize=address,undefined -g tools/ft_test.cpp src/ft_geo.cpp src/ft_receiver.cpp "$out"/*.o -o "$out/test"
"$out/test"
for flag in "" "-DFT_TEST_COMPACT"; do
  c++ -std=c++14 -fsanitize=address,undefined -g $flag tools/test_dense.cpp src/ft_receiver.cpp "$out"/*.o -o "$out/dense"
  "$out/dense"
done
c++ -std=c++14 -O1 -fsanitize=address,undefined -g tools/test_range.cpp src/ft_receiver.cpp "$out"/*.o -o "$out/range"
"$out/range"
if [ "$#" -eq 1 ]; then
  python3 - "$1" <<'PY' | "$out/test" replay
import sys, wave
with wave.open(sys.argv[1], "rb") as wav:
    assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (12000, 1, 2)
    sys.stdout.buffer.write(wav.readframes(180000))
PY
fi
