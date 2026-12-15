#!/usr/bin/env bash
# run-helpers-test.sh [-O<n>]: builds helpers-test.c with Clang (compiler-rt, libhelpers.a) and
# with GCC (libgcc.a), runs both in the emulator and compares the output (compare-helpers.py).
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
export EMU_VERSION_MIN=${EMU_VERSION_MIN:-4.2}
O=${1:--O2}
OUT=$TMPDIR/libgcc-test; mkdir -p "$OUT"
LG=${LIBGCC:-$GBT/libgcc/libgcc.a}
F="-w -marm $O -I$D"
"$D/../clang-ref" $F -c "$D/helpers-test.c" -o "$OUT/c.o" || exit 1
"$D/../gcc-cc" $F -c "$D/helpers-test.c" -o "$OUT/g.o" || exit 1
"$D/../link-static" -o "$OUT/c.exe" "$OUT/c.o" || exit 1
"$D/../link-static" --helpers="$LG" -o "$OUT/g.exe" "$OUT/g.o" || exit 1
"$D/../../emu-run" "$OUT/c.exe" > "$OUT/c.txt" 2>&1; echo "clang rc=$? lines=$(wc -l < "$OUT/c.txt")"
"$D/../../emu-run" "$OUT/g.exe" > "$OUT/g.txt" 2>&1; echo "gcc rc=$? lines=$(wc -l < "$OUT/g.txt")"
python3 "$D/compare-helpers.py" "$OUT/c.txt" "$OUT/g.txt" | tail -${DIFFLINES:-10}; exit ${PIPESTATUS[0]}
