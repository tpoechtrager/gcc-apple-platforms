#!/usr/bin/env bash
# run-layout.sh: sizeof, alignof and offsets of many types and structures, printed by a program built with
# GCC and one built with Clang, run in the emulator; any difference is listed.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
OUT=${ABI_OUT:-$TMPDIR/abi}; mkdir -p "$OUT"
python3 "$D/gen-layout.py"
$GB/xgcc -B$GB/ -static -w -marm -O0 -c "$D/layout.c" -o "$OUT/layout-g.o" 2> "$OUT/layout-g.log" || { echo "GCC does not compile layout.c"; head -3 "$OUT/layout-g.log"; exit 2; }
$D/../clang-ref -w -marm -O0 -c "$D/layout.c" -o "$OUT/layout-c.o" 2> "$OUT/layout-c.log" || { echo "Clang does not compile layout.c"; head -3 "$OUT/layout-c.log"; exit 2; }
for v in g c; do $D/../link-static -o "$OUT/layout-$v" "$OUT/layout-$v.o" && $D/../../emu-run "$OUT/layout-$v" > "$OUT/layout-$v.txt"; done
n=$(wc -l < "$OUT/layout-g.txt")
if diff <(nl -ba "$OUT/layout-g.txt") <(nl -ba "$OUT/layout-c.txt") > "$OUT/layout.diff"; then echo "layout: $n values, no difference"; else
  echo "layout: $n values, $(grep -c '^<' "$OUT/layout.diff") differ (< GCC, > Clang), see $OUT/layout.diff"; exit 1; fi
