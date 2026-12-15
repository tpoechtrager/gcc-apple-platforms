#!/usr/bin/env bash
# run-abi.sh [-O level...] [tests...]: mixed ABI tests. Each test is a pair of files
# <name>-callee.c (the functions) and <name>-caller.c (main, calls them, returns 0 if all
# is right). Both files are built with GCC and with Clang, in the four combinations
# GCC+GCC, GCC+Clang, Clang+GCC, Clang+Clang, ARM mode, at each optimization level (default
# -O0 and -O2; <name>.gccflags and <name>.clangflags add options for one compiler), linked with the runtime of the emulator and run in the emulator. A <name>-asm.S
# is built by Clang and linked into every variant. A <name>-callee.S without a -callee.c is the
# callee (assembler). Output: one line per
# variant (MODE_CALLEE and MODE_CALLER, default -marm, select ARM or Thumb per file), FAIL lines with the reason; the exit status is 1 if any variant fails.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../abi-env.sh"
if [ -n "$INSTALLED" ]; then
  # The GCC that build_gcc.sh installed, started by the wrapper, in the mode that it has by default
  # (Thumb, PIC), like Clang.
  GCC="${GCC_DRIVER:-armv7-apple-ios-gcc} -w -fpermissive $GCC_EXTRA"
  CLANG="$D/../clang-ref -w"
  DEFMODE=
else
  GCC="$GB/xgcc -B$GB/ -static -w -fpermissive -marm $GCC_EXTRA"
  CLANG="$D/../clang-ref -w -marm"
  DEFMODE=-marm
fi
levels=(); tests=()
while [ $# -gt 0 ]; do
  case "$1" in -O*) levels+=("$1");; *) tests+=("$1");; esac; shift
done
[ ${#levels[@]} = 0 ] && levels=(-O0 -O2)
python3 "$D/gen-structs.py"   # the test sr
[ ${#tests[@]} = 0 ] && tests=($(cd "$D" && ls *-caller.c | sed 's/-caller.c//'))
# armv7k: the stack is 16 byte aligned, so the test that calls with a misaligned stack does not apply,
# and Clang assumes alignment of alloca'ed vectors that it does not give (see vecmem in ABI-DIFFERENCES.md).
[ "$EMU_ARCH" = armv7k ] && [ ${#tests[@]} -gt 0 ] && tests=($(printf '%s\n' "${tests[@]}" | grep -vx -e stack -e vecmem))
OUT=${ABI_OUT:-$TMPDIR/abi}; mkdir -p "$OUT"
fail=0; n=0
run_variant() { # test level calleeCC callerCC label
  local t=$1 l=$2 cc1=$3 cc2=$4 label=$5 base="$OUT/$1$2-$5"
  local objs=()
  for part in callee caller; do
    local cc=$cc1; [ $part = caller ] && cc=$cc2
    local mode=${MODE_CALLEE-$DEFMODE}; [ $part = caller ] && mode=${MODE_CALLER-$DEFMODE}
    local src="$D/$t-$part.c"
    [ -f "$src" ] || src=$(ls "$D/$t-$part".[sS] 2>/dev/null | head -1)
    [ -f "$src" ] || continue
    local fl=; case "$cc" in "${GCC%% *}"*) [ -f "$D/$t.gccflags" ] && fl=$(cat "$D/$t.gccflags");; *) [ -f "$D/$t.clangflags" ] && fl=$(cat "$D/$t.clangflags");; esac
    case "$src" in *.c) $cc $fl $mode $l $EXTRA -I"$D" -c "$src" -o "$base-$part.o" 2> "$base-$part.log";;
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
  "$D/../link-static" -o "$base" "${objs[@]}" 2> "$base.ld.log" || { echo "FAIL $t $l $label: link: $(head -2 "$base.ld.log" | tr '\n' ' ' | cut -c1-120)"; return 1; }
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
