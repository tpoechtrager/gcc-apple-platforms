#!/usr/bin/env bash
# run-sl.sh <dir with t001_main.C ...> [test numbers...]: build the generated tests of
# gcc.dg/compat/struct-layout-1 by hand, in the combinations x:GCC y:Clang and x:Clang y:GCC at
# -O0, run them and print the failing "fail n.m" lines of each test with the definition of the
# structure n. Output: one line per failure.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
DIR=$1; shift
T=$G/gcc/testsuite/g++.dg/compat
OUT=${ABI_OUT:-$TMPDIR/abi}/slcxx${SL_OPT:--O0}; mkdir -p "$OUT"
F="-w -marm ${SL_OPT:--O0} -D__alignof__=alignof -I$T -I$DIR -DSKIP_DECIMAL_FLOAT -DDBG -I$GBT/libstdc++-v3/include -I$GBT/libstdc++-v3/include/$(basename "$GBT")"
nums=("$@"); [ ${#nums[@]} = 0 ] && nums=($(cd "$DIR" && ls t*_main.C | sed 's/_main.C//'))
for t in "${nums[@]}"; do
  # Work on a copy in which attributes right behind the * of a pointer declarator are removed:
  # GCC applies them to the pointer type (aligned lowers, packed has no effect), Clang does not
  # or the other way round. That is the same on every target.
  W2="$OUT/src-$t"; rm -rf "$W2"; mkdir -p "$W2"; cp "$DIR/${t}"_* "$W2/"
  sed -E -i 's/\*[[:space:]]*(at[a-z0-9]*)[[:space:]]/* /g' "$W2/${t}_test.h"
  DIR_ORIG=$DIR; DIR=$W2; F="-w -marm ${SL_OPT:--O0} -D__alignof__=alignof -I$T -I$DIR -DSKIP_DECIMAL_FLOAT -DDBG -I$GBT/libstdc++-v3/include -I$GBT/libstdc++-v3/include/$(basename "$GBT")"
  for p in main x y; do
    $GB/xg++ -B$GB/ -static -std=gnu++14 $F -c "$DIR/${t}_$p.C" -o "$OUT/$t-g_$p.o" 2>/dev/null
    $D/../clang-ref -x c++ -nostdinc++ ${F%%-I$W/build*} -c "$DIR/${t}_$p.C" -o "$OUT/$t-c_$p.o" 2>/dev/null
  done
  for v in "g_x c_y" "c_x g_y"; do
    set -- $v
    $D/../link-static -o "$OUT/$t-$1-$2" "$OUT/$t-g_main.o" "$OUT/$t-$1.o" "$OUT/$t-$2.o" $GBT/libstdc++-v3/libsupc++/.libs/libsupc++.a 2>/dev/null
    $D/../../emu-run "$OUT/$t-$1-$2" > "$OUT/$t-$1-$2.out" 2>&1
    rc=$?
    for f in $(grep -o "^fail [0-9]*\.[0-9]*" "$OUT/$t-$1-$2.out" | awk '{print $2}' | sort -u); do
      n=${f%.*}; m=${f#*.}
      echo "$t $1/$2 fail $f: $(grep -E "^(T|U|TX)\($n," "$DIR/${t}_test.h" | head -1 | cut -c1-90)"
    done
    [ $rc != 0 ] && [ -z "$(grep '^fail' "$OUT/$t-$1-$2.out")" ] && echo "$t $1/$2 exit $rc $(tail -1 "$OUT/$t-$1-$2.out" | cut -c1-80)"
  done
done
