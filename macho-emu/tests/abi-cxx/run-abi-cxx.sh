#!/usr/bin/env bash
# run-abi.sh [-O level...] [tests...]: mixed ABI tests. Each test is a pair of files
# <name>-callee.cc (the functions) and <name>-caller.cc (main, calls them, returns 0 if all
# is right). Both files are built with GCC and with Clang, in the four combinations
# GCC+GCC, GCC+Clang, Clang+GCC, Clang+Clang, ARM mode, at each optimization level (default
# -O0 and -O2; <name>.gccflags and <name>.clangflags add options for one compiler), linked with the runtime of the emulator and run in the emulator. A <name>-asm.S
# is built by Clang and linked into every variant. A <name>-callee.S without a -callee.cc is the
# callee (assembler). Output: one line per
# variant, FAIL lines with the reason; the exit status is 1 if any variant fails.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
L=$GBT
GI=${GI:-$W/target/gcc-ios}
# The triple of the GCC installation (armv7k-apple-darwin27.3 for watchOS) and the GCC version.
GT=${GT:-armv7-apple-darwin27.3}; GV=${GV:-16.1.0}
if [ -n "$INSTALLED" ]; then
  # The GCC that build_gcc.sh installed, started by the wrapper (Thumb, PIC by default).
  GINC="$GI/$GT/include/c++/$GV"
  GCC="${GCC_DRIVER:-armv7-apple-ios-g++} -std=gnu++17 -w -fpermissive $GCC_EXTRA"
  CLANG="$D/../clang-ref -x c++ -std=gnu++17 -stdlib=libc++ -nostdinc++ -I$GINC ${ABI_ARCH_INCLUDE:+-I$GINC/$GT/$ABI_ARCH_INCLUDE} -I$GINC/$GT -I$GINC/backward -w"
  LIBGCC=$GI/lib/gcc/$GT/$GV
  LIBS="${ABI_LIBSUPCXX:-$GI/$GT/lib/libsupc++.a}"
  EHLIB="${ABI_EHLIB:-$LIBGCC/libemutls_w.a}"
  HELPERS="${ABI_HELPERS:-$LIBGCC/libgcc.a}"
else
  GCC="$GB/xg++ -B$GB/ -static -std=gnu++17 -I$GBT/libstdc++-v3/include -I$GBT/libstdc++-v3/include/$(basename "$GBT") -I$HOME/dev/oc-implementations/features/gcc-apple-platforms/libstdc++-v3/libsupc++ -w -fpermissive -marm $GCC_EXTRA"
  CLANG="$D/../clang-ref -x c++ -std=gnu++17 -stdlib=libc++ -nostdinc++ -I$GBT/libstdc++-v3/include -I$GBT/libstdc++-v3/include/$(basename "$GBT") -I$HOME/dev/oc-implementations/features/gcc-apple-platforms/libstdc++-v3/libsupc++ -w -marm"
  EHLIB="$L/libgcc/libemutls_w.a"
  HELPERS="$L/libgcc/libgcc.a"
fi
levels=(); tests=()
while [ $# -gt 0 ]; do
  case "$1" in -O*) levels+=("$1");; *) tests+=("$1");; esac; shift
done
[ ${#levels[@]} = 0 ] && levels=(-O0 -O2)
[ ${#tests[@]} = 0 ] && tests=($(cd "$D" && ls *-caller.cc | sed 's/-caller.cc//'))
OUT=${ABI_OUT:-$TMPDIR/abi}; mkdir -p "$OUT"
fail=0; n=0
run_variant() { # test level calleeCC callerCC label
  local t=$1 l=$2 cc1=$3 cc2=$4 label=$5 base="$OUT/$1$2-$5"
  local objs=()
  for part in callee caller; do
    local cc=$cc1; [ $part = caller ] && cc=$cc2
    local src="$D/$t-$part.cc"
    [ -f "$src" ] || src=$(ls "$D/$t-$part".[sS] 2>/dev/null | head -1)
    [ -f "$src" ] || continue
    local fl=; case "$cc" in "${GCC%% *}"*) [ -f "$D/$t.gccflags" ] && fl=$(cat "$D/$t.gccflags");; *) [ -f "$D/$t.clangflags" ] && fl=$(cat "$D/$t.clangflags");; esac
    case "$src" in *.cc) $cc $fl $l $EXTRA -I"$D" -c "$src" -o "$base-$part.o" 2> "$base-$part.log";;
                   *) $CLANG -c "$src" -o "$base-$part.o" 2> "$base-$part.log";; esac
    [ -f "$base-$part.o" ] || { echo "FAIL $t $l $label: $part does not compile: $(head -1 "$base-$part.log" | cut -c1-120)"; return 1; }
    objs+=("$base-$part.o")
  done
  local asm
  for asm in "$D/$t-asm".[sS]; do
    [ -f "$asm" ] || continue
    $CLANG -c "$asm" -o "$base-asm.o" 2> "$base-asm.log" || { echo "FAIL $t $l $label: asm does not assemble: $(head -1 "$base-asm.log")"; return 1; }
    objs+=("$base-asm.o")
  done
  "$D/../link-static" --helpers="$HELPERS" -o "$base" "${objs[@]}" ${LIBS:-$L/libstdc++-v3/libsupc++/.libs/libsupc++.a} "$EHLIB" 2> "$base.ld.log" || { echo "FAIL $t $l $label: link: $(head -2 "$base.ld.log" | tr '\n' ' ' | cut -c1-120)"; return 1; }
  "$D/../../emu-run" $ABI_RUN_OPTS "$base" > "$base.out" 2> "$base.err"
  local rc=$?
  [ $rc = 0 ] || { echo "FAIL $t $l $label: exit $rc $(tail -1 "$base.err" | cut -c1-100)"; return 1; }
  return 0
}
for t in "${tests[@]}"; do
  for l in "${levels[@]}"; do
    for v in "GCC:GCC:$GCC:$GCC" "GCC-callee/Clang-caller:CG:$GCC:$CLANG" "Clang-callee/GCC-caller:GC:$CLANG:$GCC" "Clang:CC:$CLANG:$CLANG"; do
      IFS=: read -r name label c1 c2 <<< "$v"
      n=$((n+1))
      run_variant "$t" "$l" "$c1" "$c2" "$label" || fail=$((fail+1))
    done
  done
done
echo "abi: $n runs, $fail failed"
[ $fail = 0 ]
