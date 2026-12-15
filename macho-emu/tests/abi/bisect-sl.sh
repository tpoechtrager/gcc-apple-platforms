#!/usr/bin/env bash
# bisect-sl.sh <dir> <test> <first> <last>: run the lines first..last (1 based) of <test>_test.h of a
# generated struct-layout-1 test as a test of its own, x GCC / y Clang and x Clang / y GCC at -O0.
# Prints the exit status and the failures of both. Used to find the structure that fails.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
DIR=$1; t=$2; a=$3; b=$4
T=$G/gcc/testsuite/gcc.dg/compat
O=$TMPDIR/abi/bis; rm -rf "$O"; mkdir -p "$O"; cp "$DIR/${t}"_* "$O/"
sed -E -i 's/\*[[:space:]]*(at[a-z0-9]*)[[:space:]]/* /g' "$O/${t}_test.h"
sed -n "${a},${b}p" "$DIR/${t}_test.h" | sed -E 's/\*[[:space:]]*(at[a-z0-9]*)[[:space:]]/* /g' > "$O/${t}_test.h"
F="-w -marm ${SL_OPT:--O0} -D__alignof__=_Alignof -I$T -I$O -DSKIP_DECIMAL_FLOAT -DDBG"
for p in main x y; do
  $GB/xgcc -B$GB -static $F -c "$O/${t}_$p.c" -o "$O/g_$p.o" 2>/dev/null || echo "gcc compile $p failed"
  $D/../clang-ref $F -c "$O/${t}_$p.c" -o "$O/c_$p.o" 2>/dev/null
done
for v in "g_x c_y" "c_x g_y"; do set -- $v
  $D/../link-static -o "$O/r" "$O/g_main.o" "$O/$1.o" "$O/$2.o" 2>/dev/null
  $D/../../emu-run "$O/r" > "$O/out" 2>&1; echo "$1/$2 rc=$? $(grep -c '^fail' "$O/out") fails $(grep -v '^fail' "$O/out" | head -1 | cut -c1-80)"
done
