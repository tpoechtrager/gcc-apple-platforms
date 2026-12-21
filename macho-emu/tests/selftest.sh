#!/usr/bin/env bash
# Self test of the emulator: every program of selftest/ in ARM and Thumb mode must end
# the way the table says. Run: selftest.sh [-v]
. "$(dirname "$0")/../env.sh"
# EMU_RUN is the loader to test (default emu-run); a relative path is relative to the directory of
# macho-emu.
EMU_RUN=${EMU_RUN:-emu-run}; case $EMU_RUN in /*) ;; *) EMU_RUN=$B/$EMU_RUN;; esac
# EMU_NATIVE=1 runs the programs with emu-run --native (a host thread for every guest thread); with EMU_GREEN=1 also
# --green-threads (the threads take turns on one CPU).
NATIVE_OPT=; NSUF=; [ "${EMU_NATIVE:-0}" = 1 ] && { NATIVE_OPT=--native; NSUF=-native; }   # NSUF only names the output directory
[ "${EMU_NATIVE:-0}" = 1 ] && [ "${EMU_GREEN:-0}" = 1 ] && { NATIVE_OPT="--native --green-threads"; NSUF=-native-green; }
OUT=${SELFTEST_OUT:-$TMPDIR/selftest-$EMU_ARCH$NSUF}; mkdir -p "$OUT"
# EMU_PREBUILT=1: the test programs in $OUT were built on another host (a Linux run of this script, copied over, for
# example to a Mac, where there are no SDKs and no ld64). Nothing is compiled or linked; every build command is a no-op.
CLANG_REF=$B/tests/clang-ref; LINK_STATIC=$B/tests/link-static
if [ "${EMU_PREBUILT:-0}" = 1 ]; then CLANG_REF=true; LINK_STATIC=true; LD=true; fi
# Without an SDK nothing can be built; env.sh has already said which one is missing.
if [ "${EMU_PREBUILT:-0}" != 1 ] && [ ! -d "$SDK" ]; then
  echo "selftest: $EMU_ARCH skipped, no SDK"
  exit 0
fi
# id source expected-exit-codes (space separated alternatives) [-- loader options]
# 116~0: should fault, but Unicorn does not (known limit, reported, not a failure)
TABLE='
wrong wrong 1
exit0 exit0 0
exit3 exit3 3
retmain retmain 5
abort abort 134
undef undef 111
nullread nullread 112
nullwrite nullwrite 113
jump0 jump0 114
writetext writetext 115
loop loop 117 -- --timeout 1
stackoverflow stackoverflow 112 113
guards guards 112
vfp vfp 0
unaligned unaligned 0
ldrd ldrd 116~0
ldm ldm 116~0
vldm vldm 116~0
ldrd+align ldrd 116 -- --check-align
ldm+align ldm 116 -- --check-align
vldm+align vldm 116 -- --check-align
strd+align strd 116 -- --check-align
stm+align stm 116 -- --check-align
vstm+align vstm 116 -- --check-align
ldrexd+align ldrexd 116 -- --check-align
aligned-multi+align aligned-multi 0 -- --check-align
hint+align hint 116 -- --check-align
hint-store+align hint-store 116 -- --check-align
hint-ok+align hint-ok 0 -- --check-align
hint-ok hint-ok 0
unaligned+align unaligned 0 -- --check-align
bkpt bkpt 121
print print 0
vm vm 0
'
if [ $EMU_ARCH = armv6 ]; then
  TABLE=$(echo "$TABLE" | grep -vE '^(hint|aligned-multi)')
  for i in movw ubfx dmb sdiv neon rbit mls; do TABLE="$TABLE
v7-$i v7-$i 111"; done
  TABLE="$TABLE
v6-ok v6-ok 0"
fi
if [ $EMU_ARCH = armv7k ]; then
  # Cortex-A7: integer divide, 16 byte aligned stack, DWARF unwinding (forced unwind with cleanups).
  TABLE="$TABLE
idiv idiv 0
stack16 stack16 0
unwind unwind 0"
fi
if [ $EMU_ARCH = arm64 ] || [ $EMU_ARCH = arm64_32 ]; then
  # arm64, arm64_32 (Darwin): one mode, no Thumb. The same exit codes as for 32-bit ARM, where they apply.
  TABLE='
exit0 exit0 0
exit3 exit3 3
retmain retmain 5
abort abort 134
undef a64-undef 111
bkpt a64-bkpt 121
nullread nullread 112
nullwrite nullwrite 113
jump0 jump0 114
writetext writetext 115
loop loop 117 -- --timeout 1
stackoverflow stackoverflow 112 113
guards guards 112
print print 0
vm a64-vm 0
vfp a64-fp 0
neon a64-neon 0
sp a64-sp 0
setjmp a64-setjmp 0
varargs a64-varargs 0
unaligned a64-unaligned 0
exclusive a64-exclusive 116
exclusive+align a64-exclusive 116 -- --check-align
ldar a64-ldar 116~0
ldar+align a64-ldar 116 -- --check-align
unaligned+align a64-unaligned 0 -- --check-align
sp+align a64-sp 0 -- --check-align
'
fi
if [ $EMU_ARCH = arm64 ]; then
  TABLE="$TABLE
tlv a64-tlv 0"
fi
case $EMU_ARCH in armv6 | armv7 | armv7s | armv7k)
  # The thread-local variables of Darwin on 32-bit ARM: ld64 needs iOS 9 (watchOS 2) for them.
  TABLE="$TABLE
tlv a64-tlv 0
thr-sjlj thr-sjlj 0 -- --timeout 60"
  if [ $EMU_ARCH = armv7k ]; then TLV_TARGET=armv7k-apple-watchos2.0 TLV_MIN=2.0; else TLV_TARGET=$EMU_ARCH-apple-ios9.0 TLV_MIN=9.0; fi;;
esac
if [ $EMU_ARCH = arm64_32 ]; then
  # ILP32 on AArch64: the checks that only apply to 4 byte pointers.
  TABLE="$TABLE
ilp32 a32-ilp32 0
highfetch a32-highfetch 0
tls a32-tls 0"
fi
if [ $EMU_ARCH = x86_64 ]; then
  # x86_64 (simulators and Mac Catalyst): one mode. 121 is a CPU exception that is no memory fault.
  TABLE='
exit0 exit0 0
exit3 exit3 3
retmain retmain 5
abort abort 134
undef x86-undef 111
bkpt x86-bkpt 121
div0 x86-div0 121
nullread nullread 112
nullwrite nullwrite 113
jump0 jump0 114
writetext writetext 115
loop loop 117 -- --timeout 1
stackoverflow stackoverflow 112 113
guards guards 112
print print 0
vm x86-vm 0
sse x86-sse 0
int128 x86-int128 0
setjmp a64-setjmp 0
varargs a64-varargs 0
fp a64-fp 0
tls x86-tls 0
spawn-self spawn-self 113
commpage x86-commpage 0
movaps x86-movaps 121~0 112
'
  if [ -n "$NATIVE_OPT" ]; then   # a fault is a signal: SIGSEGV is 112 for every kind of memory fault
    TABLE=$(echo "$TABLE" | sed -E 's/^((nullwrite|jump0|writetext|spawn-self) [^ ]+) [0-9]+/\1 112/')
  fi
fi
if [ $EMU_ARCH = arm64 ] || [ $EMU_ARCH = arm64_32 ] || [ $EMU_ARCH = x86_64 ]; then
  TABLE="$TABLE
libc-posix-misc libc-posix-misc 0
chkstk chkstk 0
chkstk-plain chkstk 0 -- --env MODE=plain
chkstk-hole chkstk 112 -- --env MODE=hole"
fi
# Threads (the loader switches between the guest threads, see README).
TABLE="$TABLE
arc4random arc4random 0
readdir readdir 0
spawn-host spawn-host 0 -- --timeout 60
mkstemp mkstemp 0
chdir chdir 0
mach-host mach-host 0
stubs stubs 0
thr-mutex thr-mutex 0 -- --timeout 60
thr-cond thr-cond 0 -- --timeout 60
thr-barrier thr-barrier 0 -- --timeout 60
thr-cas thr-cas 0 -- --timeout 60
thr-excl thr-excl 0 -- --timeout 60
thr-join thr-join 0 -- --timeout 60
thr-tls thr-tls 0 -- --timeout 60
thr-key-dtor thr-key-dtor 0 -- --timeout 60
tlv-dtor-order tlv-dtor-order 0 -- --timeout 60
thr-fp thr-fp 0 -- --timeout 60
thr-preempt thr-preempt 0 -- --timeout 60 --env ROUNDS=400 --slice 1500
thr-many thr-many 0 -- --timeout 60
thr-deadlock thr-deadlock 122 -- --timeout 60
thr-sleep thr-sleep 0 -- --timeout 60
thr-sync-api thr-sync-api 0 -- --timeout 60
thr-thread-api thr-thread-api 0 -- --timeout 60
thr-cancel thr-cancel 0 -- --timeout 60
thr-stress thr-stress 0 -- --timeout 120
clock clock 0 -- --timeout 60 --env NOW=@NOW@
clock-fixed clock 0 -- --timeout 60 --fixed-clock --env FIXED=1
cpus cpus 0 -- --timeout 60 --env CPUS=@CPUS@
thr-exit-fault thr-exit 112 -- --timeout 60 --env MODE=fault
thr-exit-abort thr-exit 134 -- --timeout 60 --env MODE=abort
thr-exit-exit thr-exit 3 -- --timeout 60 --env MODE=exit
thr-exit-main thr-exit 0 -- --timeout 60 --env MODE=main
thr-exit-mainexit thr-exit 7 -- --timeout 60 --env MODE=mainexit
thr-malloc thr-malloc 0 -- --timeout 120
bigheap bigheap 0 -- --timeout 300
madvise madvise 0
thr-atomic thr-atomic 0 -- --timeout 120
thr-tlsmany thr-tlsmany 0 -- --timeout 120
thr-live thr-live 0 -- --timeout 300 --env N=@LIVE@ @LIMIT@
dispatch-many dispatch-many 0 -- --timeout 300 --env N=64"
# libdispatch (libc/dispatch.c) and the libSystem functions of Xcode's ld
TABLE="$TABLE
thr-dispatch thr-dispatch 0 -- --timeout 120
ld-libc ld-libc 0"
# EMU_HOSTTESTS=1 adds the checks of the host interface (file information, errno values, process creation). They
# are not part of the default run and need the Unicorn loader (no fork in --native).
if [ "${EMU_HOSTTESTS:-0}" = 1 ] && [ -z "$NATIVE_OPT" ]; then
  TABLE="$TABLE
hostio hostio 0
process process 0 -- --env INHERITED=guest
fork-exit fork-exit 0 -- --timeout 20
pipe pipe 0 -- --timeout 60
exec-env exec-env 0 -- --timeout 60 --env INHERITED=guest"
fi
if [ $EMU_ARCH = x86_64 ]; then   # no ldxr: lock cmpxchg
  TABLE=$(echo "$TABLE" | grep -v '^thr-excl ')
  TABLE="$TABLE
thr-lock x86-lock 0 -- --timeout 60"
fi
# --native on ARM: a fault is a signal, and SIGSEGV and SIGBUS are 112 (alignment faults are SIGBUS, and the
# kernel does not fault where Unicorn is told to, so the table accepts what the CPU does)
if [ -n "$NATIVE_OPT" ] && [ $EMU_ARCH != x86_64 ]; then
  TABLE=$(echo "$TABLE" | sed -E 's/^((nullwrite|jump0|writetext) [^ ]+) [0-9]+/\1 112/; s/ 116~0/ 112 0/; s/ 116( |$)/ 112\1/')
fi
# highfetch needs a processor that ignores the upper half of a branch target, as the ones of arm64_32 do. An aarch64
# Linux host branches to the full 64-bit address and faults.
[ -n "$NATIVE_OPT" ] && [ $EMU_ARCH = arm64_32 ] && TABLE=$(echo "$TABLE" | grep -v '^highfetch ')
# Unicorn and the green threads of the native mode run on one CPU: fewer rounds for the stress tests.
if [ -z "$NATIVE_OPT" ] || [ "${EMU_GREEN:-0}" = 1 ]; then
  TABLE=$(echo "$TABLE" | sed -E 's/^(thr-malloc thr-malloc 0 -- --timeout 120)$/\1 --env ROUNDS=300/; s/^(thr-atomic thr-atomic 0 -- --timeout 120)$/\1 --env ROUNDS=3000/; s/^(thr-tlsmany thr-tlsmany 0 -- --timeout 120)$/\1 --env ITER=100/; s/^(thr-dispatch thr-dispatch 0 -- --timeout 120)$/\1 --env ROUNDS=300/')
fi
# Real threads cannot detect a deadlock: the time limit ends the run (117).
if [ -n "$NATIVE_OPT" ] && [ "${EMU_GREEN:-0}" != 1 ]; then
  TABLE=$(echo "$TABLE" | sed -E 's/^(thr-deadlock thr-deadlock) 122 -- --timeout 60/\1 117 -- --timeout 3/; s/^(thr-sleep thr-sleep 0 -- --timeout 60)$/\1 --env REAL=1/')
fi
# Natively the timer ends the turns of the green threads: shorter turns and more work than under Unicorn.
if [ -n "$NATIVE_OPT" ]; then
  TABLE=$(echo "$TABLE" | sed -E 's/^(thr-preempt thr-preempt 0 -- --timeout 60) .*/\1 --env ROUNDS=20000 --slice-us 100/; s/^(thr-many thr-many 0 -- --timeout 60)$/\1 --env ROUNDS=2000 --slice-us 200/')
fi
# The clock test compares the real time with the host's. The program sees the CPUs that the loader may run on with
# --native and real threads, else one.
CPUS=1
[ -n "$NATIVE_OPT" ] && [ "${EMU_GREEN:-0}" != 1 ] && CPUS=$(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc)
# 1000 threads at once with real threads, fewer where they take turns on one CPU. 64-bit programs also run into the
# limit of 4096 threads (the stacks of the others come from 1 GB of address space).
LIVE=200; LIMIT=
[ "$CPUS" != 1 ] && LIVE=1000
[ "$CPUS" != 1 ] && { [ $EMU_ARCH = arm64 ] || [ $EMU_ARCH = x86_64 ]; } && LIMIT="--env LIMIT=1"
TABLE=$(echo "$TABLE" | sed "s/@NOW@/$(date +%s)/; s/@CPUS@/$CPUS/; s/@LIVE@/$LIVE/; s/@LIMIT@/$LIMIT/")
# EMU_ONLY=<regex of test ids> runs only those tests and skips the checks after the table. EMU_REPEAT=N runs each
# of them N times (EMU_JOBS at a time, default 6), for stress runs of the thread tests; a run counts as a failure
# when its exit code is not one the table accepts.
stress() { # id mode want opts
  local id=$1 mode=$2 want=$3 opts=$4 i j=0 bad=0 rc w ok
  for i in $(seq 1 "$EMU_REPEAT"); do
    ( "$EMU_RUN" $NATIVE_OPT $opts "$OUT/$id$mode" arg1 > "$OUT/$id$mode.s$i.out" 2> "$OUT/$id$mode.s$i.err"
      echo $? > "$OUT/$id$mode.s$i.rc" ) &
    j=$((j+1)); [ $j -ge "${EMU_JOBS:-6}" ] && { wait -n; j=$((j-1)); }
  done
  wait
  for i in $(seq 1 "$EMU_REPEAT"); do
    rc=$(cat "$OUT/$id$mode.s$i.rc" 2>/dev/null); ok=0
    for w in $want; do [ "$rc" = "${w#*~}" ] || [ "$rc" = "${w%~*}" ] && ok=1; done
    if [ $ok = 1 ]; then rm -f "$OUT/$id$mode.s$i".*
    else bad=$((bad+1)); echo "FAIL $id $mode run $i: exit $rc: $(tail -1 "$OUT/$id$mode.s$i.err")"; fi
  done
  [ $bad = 0 ] && echo "stress $id $mode: $EMU_REPEAT runs ok" || fail=$((fail+1))
}
fail=0; n=0
MODES='-marm -mthumb'; [ $EMU_ARCH = armv6 ] && MODES=-marm
[ $EMU_ARCH = arm64 ] || [ $EMU_ARCH = arm64_32 ] || [ $EMU_ARCH = x86_64 ] && MODES=none
check() { # id mode
  local id=$1 mode=$2 want opts line name src modeflags=$2
  [ "$mode" = none ] && modeflags=
  line=$(echo "$TABLE" | grep "^$id ")
  name=$(echo "$line" | awk '{print $2}'); src=$B/tests/selftest/$name.c
  want=${line#$id $name }; opts=
  if [[ $want == *" -- "* ]]; then opts=${want#* -- }; want=${want%% -- *}; fi
  local cflags=; [ "$name" = unwind -o "$name" = thr-sjlj ] && cflags=-fexceptions
  [ "$name" = thr-dispatch ] && cflags=-fblocks
  local tenv=(env); [ "$id" = tlv ] && [ -n "$TLV_TARGET" ] && tenv=(env EMU_TARGET=$TLV_TARGET EMU_VERSION_MIN=$TLV_MIN)
  "${tenv[@]}" "$CLANG_REF" -O2 $modeflags $cflags -c "$src" -o "$OUT/$id$mode.o" 2> "$OUT/$id$mode.cc.log" \
    && "${tenv[@]}" "$LINK_STATIC" -o "$OUT/$id$mode" "$OUT/$id$mode.o" 2> "$OUT/$id$mode.ld.log"
  if [ ! -x "$OUT/$id$mode" ]; then echo "FAIL $id $mode: does not build"; fail=$((fail+1)); return; fi
  if [ "${EMU_REPEAT:-1}" -gt 1 ]; then n=$((n+1)); stress "$id" "$mode" "$want" "$opts"; return; fi
  "$EMU_RUN" $NATIVE_OPT $opts "$OUT/$id$mode" arg1 > "$OUT/$id$mode.out" 2> "$OUT/$id$mode.err"
  local rc=$? ok=0 w
  for w in $want; do
    if [[ $w == *~* ]]; then
      [ "$rc" = "${w%~*}" ] && ok=1
      if [ "$rc" = "${w#*~}" ]; then echo "limit $id $mode: not detected (Unicorn does not fault)"; ok=1; fi
    else
      [ "$rc" = "$w" ] && ok=1
    fi
  done
  if [ $ok = 1 ] && [ $id = thr-malloc ]; then   # every line of every thread arrived whole
    local r=2000 want; [[ $opts =~ ROUNDS=([0-9]+) ]] && r=${BASH_REMATCH[1]}
    want=$((8 * ((r + 99) / 100)))
    if [ "$(grep -cE '^thread [1-8] line [0-9]+ ok$' "$OUT/$id$mode.out")" != $want ] || [ "$(wc -l < "$OUT/$id$mode.out")" != $want ]; then
      ok=0; echo "  output of $id is not $want whole lines"
    fi
  fi
  if [ $ok = 1 ] && [ $id = print ]; then
    if ! diff -q "$OUT/print.host.out" "$OUT/$id$mode.out" >/dev/null; then ok=0; echo "  output differs:"; diff "$OUT/print.host.out" "$OUT/$id$mode.out" | head; fi
  fi
  n=$((n+1))
  if [ $ok = 1 ]; then [ "$VERBOSE" = 1 ] && echo "ok   $id $mode (exit $rc): $(tail -1 "$OUT/$id$mode.err")"
  else echo "FAIL $id $mode: exit $rc, expected $want: $(tail -1 "$OUT/$id$mode.err")"; fail=$((fail+1)); fi
}
[ "$1" = -v ] && VERBOSE=1
# Reference output of print.c from the host compiler.
${HOSTCC:-cc} -w -o "$OUT/print.host" "$B/tests/selftest/print.c" && env -i "$OUT/print.host" arg1 > "$OUT/print.host.out"
# Real threads run at the same time: 4 busy threads take about as long as 1 (not 4 times as long). Only with --native
# without --green-threads, and with at least 4 CPUs.
parallel_check() {
if [ -n "$NATIVE_OPT" ] && [ "${EMU_GREEN:-0}" != 1 ] && [ "$(nproc)" -ge 4 ]; then
  hm=${MODES%% *}; [ "$hm" = none ] && hm=
  "$CLANG_REF" -O2 $hm -c "$B/tests/selftest/thr-parallel.c" -o "$OUT/thr-parallel.o" 2> "$OUT/thr-parallel.cc.log" \
    && "$LINK_STATIC" -o "$OUT/thr-parallel" "$OUT/thr-parallel.o" 2> "$OUT/thr-parallel.ld.log"
  n=$((n+1))
  if [ ! -x "$OUT/thr-parallel" ]; then echo "FAIL thr-parallel: does not build"; fail=$((fail+1)); else
    tm() { local t0=$(date +%s.%N); env "$@" "$EMU_RUN" $NATIVE_OPT --timeout 120 "$OUT/thr-parallel" > /dev/null 2>&1; echo "$t0 $(date +%s.%N)" | awk '{printf "%.3f", $2 - $1}'; }
    # Several tries: the CPUs of a phone or a build host may be busy.
    best=; t1=; t4=
    for try in 1 2 3; do
      t1=$(tm THREADS=1); t4=$(tm THREADS=4)
      ratio=$(awk -v a=$t1 -v b=$t4 'BEGIN {printf "%.2f", b / a}')
      [ -z "$best" ] || awk -v a=$ratio -v b=$best 'BEGIN {exit !(a < b)}' && best=$ratio
      awk -v r=$best 'BEGIN {exit !(r < 2.5)}' && break
    done
    if ! awk -v r=$best 'BEGIN {exit !(r < 2.5)}'; then
      echo "FAIL thr-parallel: 4 threads took $best times as long as 1 (1: ${t1}s, 4: ${t4}s)"; fail=$((fail+1))
    elif [ "${VERBOSE:-0}" = 1 ]; then echo "ok   thr-parallel: 4 threads took $best times as long as 1"; fi
  fi
fi
}
cxx_threads_check() {
# Threads with libc++ (LIBCXX=1): std::thread, mutex and condition variable, exceptions and statics in several threads.
# The test uses thread_local, which armv6, armv7 and armv7s do not have.
case $EMU_ARCH in armv6|armv7|armv7s) return;; esac
if [ -f "$RT/libc++.1.dylib" ]; then
  if [ "${EMU_PREBUILT:-0}" != 1 ]; then
    "$CLANG_REF" --driver-mode=g++ -O1 -std=c++20 -fuse-ld="$LD" $EMU_CXXFLAGS "$B/tests/selftest/thr-cxx.cpp" -o "$OUT/thr-cxx" > "$OUT/thr-cxx.ld.log" 2>&1
  fi
  if [ -x "$OUT/thr-cxx" ] || [ "${EMU_PREBUILT:-0}" != 1 ]; then
    n=$((n+1))
    if [ ! -x "$OUT/thr-cxx" ]; then echo "FAIL thr-cxx: does not build"; fail=$((fail+1)); else
      "$EMU_RUN" $NATIVE_OPT --timeout 120 "$OUT/thr-cxx" > "$OUT/thr-cxx.out" 2> "$OUT/thr-cxx.err"; rc=$?
      if [ $rc != 0 ]; then echo "FAIL thr-cxx: exit $rc: $(grep FAIL "$OUT/thr-cxx.out" | tr '\n' ' ')$(tail -1 "$OUT/thr-cxx.err")"; fail=$((fail+1)); fi
    fi
  fi
fi
}
for id in $(echo "$TABLE" | awk 'NF {print $1}'); do
  [ -n "$EMU_ONLY" ] && ! [[ $id =~ $EMU_ONLY ]] && continue
  for mode in $MODES; do check $id $mode; done
done
if [ -z "$EMU_ONLY" ] || [[ thr-parallel =~ $EMU_ONLY ]]; then parallel_check; fi
if [ -n "$EMU_ONLY" ] && [[ thr-cxx =~ $EMU_ONLY ]]; then cxx_threads_check; fi
[ -n "$EMU_ONLY" ] && { # isatty and TIOCGWINSZ (tcgetattr always fails): no terminal for a pipe, and, when script (util-linux) exists, a terminal of the
# size that stty sets in a pseudo-terminal.
tm=${MODES%% *}; [ "$tm" = none ] && tm=
"$CLANG_REF" -O2 $tm -c "$B/tests/selftest/terminal.c" -o "$OUT/terminal.o" 2> "$OUT/terminal.cc.log" \
  && "$LINK_STATIC" -o "$OUT/terminal" "$OUT/terminal.o" 2> "$OUT/terminal.ld.log"
n=$((n+1))
if [ ! -x "$OUT/terminal" ]; then echo "FAIL terminal: does not build"; fail=$((fail+1))
else
  echo | "$EMU_RUN" $NATIVE_OPT "$OUT/terminal" none 2>&1 | cat > "$OUT/terminal.out"; rc=${PIPESTATUS[1]}
  [ $rc = 0 ] || { echo "FAIL terminal: none: check $rc failed"; fail=$((fail+1)); }
  if command -v script > /dev/null && script -q -E never -c true /dev/null > /dev/null 2>&1; then
    n=$((n+1))
    script -q -e -E never -c "stty rows 31 cols 97; $EMU_RUN $NATIVE_OPT $OUT/terminal tty 31 97" /dev/null > "$OUT/terminal.tty.out" 2>&1
    rc=$?
    [ $rc = 0 ] || { echo "FAIL terminal: tty: check $rc failed (see $OUT/terminal.tty.out)"; fail=$((fail+1)); }
  fi
fi
echo "selftest: $n checks, $fail failed"; [ $fail = 0 ]; exit; }
# Raw exit: atexit handlers do not run when main returns with crt1-raw.o.
"$LINK_STATIC" --raw-exit -o "$OUT/print-raw" "$OUT/print${MODES%% *}.o" 2>/dev/null
"$EMU_RUN" $NATIVE_OPT "$OUT/print-raw" arg1 | grep -q '^atexit$' && { echo "FAIL raw exit ran atexit handlers"; fail=$((fail+1)); }
# A signed executable (LC_CODE_SIGNATURE) runs. CODESIGN is the codesign of OSXCross tools (or of macOS); it is
# not part of the SDK, so the check is skipped without it.
CODESIGN=${CODESIGN:-$(command -v codesign codesign.exe "$HOME/dev/osxcross-tools/codesign/codesign.exe" 2>/dev/null | head -1)}
if [ "${EMU_PREBUILT:-0}" != 1 ] && [ -n "$CODESIGN" ]; then
  n=$((n+1))
  cp "$OUT/exit3${MODES%% *}" "$OUT/signed" \
    && "$CODESIGN" -s - -f "$OUT/signed" > "$OUT/signed.log" 2>&1
  if ! "$CLANG_DIR/llvm-objdump" --macho --private-headers "$OUT/signed" 2>/dev/null | grep -q LC_CODE_SIGNATURE; then
    echo "FAIL signed: codesign did not sign (see $OUT/signed.log)"; fail=$((fail+1))
  else
    "$EMU_RUN" $NATIVE_OPT "$OUT/signed" > /dev/null 2> "$OUT/signed.err"; rc=$?
    [ $rc = 3 ] || { echo "FAIL signed: exit $rc, expected 3: $(tail -1 "$OUT/signed.err")"; fail=$((fail+1)); }
  fi
fi
# The system call stubs are part of the C library: pthread_cond_wait releases the mutex and then calls emu_tblock,
# and a switch in between (inside the stub) loses a wakeup. The scheduler only keeps __emulibc free of switches.
if [ "${EMU_PREBUILT:-0}" != 1 ]; then
  n=$((n+1))
  outside=$("$CLANG_DIR/llvm-nm" -m "$OUT/thr-cond${MODES%% *}" 2>&1 | grep -E ' _emu_(fwait|fwake|tyield)$' | grep -v '(__TEXT,__emulibc)')
  [ -n "$outside" ] && { echo "FAIL system call stubs outside __emulibc: $(echo $outside)"; fail=$((fail+1)); }
fi
n=$((n+1))
# --timeout ends a run that waits in a host call: hang-read reads stdin, a pipe whose writer stays open for 20
# seconds.
hm=${MODES%% *}; [ "$hm" = none ] && hm=
"$CLANG_REF" -O2 $hm -c "$B/tests/selftest/hang-read.c" -o "$OUT/hang-read.o" 2> "$OUT/hang-read.cc.log" \
  && "$LINK_STATIC" -o "$OUT/hang-read" "$OUT/hang-read.o" 2> "$OUT/hang-read.ld.log"
n=$((n+1))
if [ ! -x "$OUT/hang-read" ]; then echo "FAIL hang-read: does not build"; fail=$((fail+1)); else
  rm -f "$OUT/hang.fifo"; mkfifo "$OUT/hang.fifo"
  sleep 20 > "$OUT/hang.fifo" & slp=$!
  t0=$SECONDS
  "$EMU_RUN" $NATIVE_OPT --timeout 1 "$OUT/hang-read" < "$OUT/hang.fifo" > /dev/null 2> "$OUT/hang-read.err"; rc=$?
  t1=$((SECONDS - t0))
  kill $slp 2>/dev/null; wait $slp 2>/dev/null
  if [ $rc != 117 ] || [ $t1 -ge 10 ]; then
    echo "FAIL hang-read: exit $rc after ${t1}s, expected 117 after about 1s: $(tail -1 "$OUT/hang-read.err")"; fail=$((fail+1))
  fi
fi
if [ $EMU_ARCH != armv6 ] && [ $EMU_ARCH != arm64 ] && [ $EMU_ARCH != arm64_32 ] && [ $EMU_ARCH != x86_64 ]; then
# Thumb entry point, without the runtime.
raw_link() { "$LD" -arch $EMU_ARCH -static -e start $EMU_LD_MIN $EMU_VER -o "$@" 2>&1 | grep -v "directory not found"; }
"$CLANG_REF" -c "$B/tests/selftest/thumbentry.S" -o "$OUT/thumbentry.o" && raw_link "$OUT/thumbentry" "$OUT/thumbentry.o"
"$EMU_RUN" $NATIVE_OPT "$OUT/thumbentry"; rc=$?; n=$((n+1))
[ $rc = 42 ] || { echo "FAIL thumbentry: exit $rc, expected 42"; fail=$((fail+1)); }
# A PIE image and a dyld linked image are refused.
"$CLANG_REF" -c "$B/tests/selftest/thumbentry.S" -o "$OUT/pie.o"
raw_link "$OUT/pie" -pie "$OUT/pie.o" >/dev/null 2>&1
if [ -x "$OUT/pie" ]; then "$EMU_RUN" $NATIVE_OPT "$OUT/pie" 2>/dev/null; rc=$?; n=$((n+1))
  [ $rc = 118 ] || { echo "FAIL pie: exit $rc, expected 118"; fail=$((fail+1)); }; fi
fi
if [ $EMU_ARCH = arm64_32 ] || [ $EMU_ARCH = x86_64 ]; then
# A dyld-linked image (stubs, lazy and non-lazy pointers, bound by the loader to the C library image) and a
# thread-local variable in one.
TLS=a32-tls; [ $EMU_ARCH = x86_64 ] && TLS=x86-tls
for name in print $TLS; do
  "$CLANG_REF" -O2 -c "$B/tests/selftest/$name.c" -o "$OUT/dyn-$name.o" 2> "$OUT/dyn-$name.cc.log" \
    && SDKROOT=$SDK "$LD" -arch $EMU_ARCH $EMU_LD_MIN $EMU_VERSION_MIN $EMU_LD_SDK -syslibroot "$SDK" -lSystem "$OUT/dyn-$name.o" \
       -o "$OUT/dyn-$name" > "$OUT/dyn-$name.ld.log" 2>&1
  n=$((n+1))
  if [ ! -x "$OUT/dyn-$name" ]; then echo "FAIL dyn-$name: does not build"; fail=$((fail+1)); continue; fi
  "$EMU_RUN" $NATIVE_OPT "$OUT/dyn-$name" arg1 > "$OUT/dyn-$name.out" 2> "$OUT/dyn-$name.err"; rc=$?
  [ $rc = 0 ] || { echo "FAIL dyn-$name: exit $rc: $(tail -1 "$OUT/dyn-$name.err")"; fail=$((fail+1)); continue; }
  if [ $name = print ] && ! diff -q "$OUT/print.host.out" "$OUT/dyn-$name.out" > /dev/null; then
    echo "FAIL dyn-$name: output differs"; fail=$((fail+1))
  fi
done
fi
if [ $EMU_ARCH = arm64_32 ] && [ -z "$NATIVE_OPT" ]; then
# An image with chained fixups of the 32-bit pointer format (DYLD_CHAINED_PTR_32), several
# chain starts in a page, binds in data and thread-local variables. It is prebuilt, as the ld64 of this
# directory cannot link chained fixups (see selftest/chained32.c). The thread needs the Unicorn loader.
"$EMU_RUN" "$B/tests/selftest/chained32.arm64_32" > "$OUT/chained32.out" 2> "$OUT/chained32.err"; rc=$?; n=$((n+1))
[ $rc = 0 ] && grep -q '^chained32: done$' "$OUT/chained32.out" \
  || { echo "FAIL chained32: exit $rc: $(head -3 "$OUT/chained32.out" "$OUT/chained32.err" | tr '\n' ' ')"; fail=$((fail+1)); }
fi
if [ $EMU_ARCH = x86_64 ]; then
# A universal binary (armv7, arm64, x86_64; the exit code names the slice that ran): without options the
# emulator takes the 32-bit ARM slice, --native the slice of the host, --arch the named one.
[ "${EMU_PREBUILT:-0}" = 1 ] && LIPO=true
for a in armv7 arm64 x86_64; do
  env -u EMU_TARGET -u EMU_PLATFORM -u EMU_VERSION_MIN EMU_ARCH=$a "$CLANG_REF" -O2 -c "$B/tests/selftest/fatarch.c" \
    -o "$OUT/fatarch-$a.o" 2> "$OUT/fatarch.cc.log" \
    && env -u EMU_TARGET -u EMU_PLATFORM -u EMU_VERSION_MIN EMU_ARCH=$a "$LINK_STATIC" -o "$OUT/fatarch-$a" \
    "$OUT/fatarch-$a.o" 2> "$OUT/fatarch.ld.log"
done
"$LIPO" -create "$OUT/fatarch-armv7" "$OUT/fatarch-arm64" "$OUT/fatarch-x86_64" -output "$OUT/fatarch" 2> "$OUT/fatarch.lipo.log"
if [ -n "$NATIVE_OPT" ]; then FAT='-:64 x86_64:64 armv7s:118'
else FAT='-:9 armv7:9 arm64:8 x86_64:64 armv7s:118'; fi
for t in $FAT; do
  a=${t%:*}; want=${t#*:}; opts=; [ $a != - ] && opts="--arch $a"
  "$EMU_RUN" $NATIVE_OPT $opts "$OUT/fatarch" > /dev/null 2> "$OUT/fatarch.err"; rc=$?; n=$((n+1))
  [ $rc = $want ] || { echo "FAIL fatarch ${opts:-(no --arch)}: exit $rc, expected $want: $(tail -1 "$OUT/fatarch.err")"; fail=$((fail+1)); }
done
fi
case $EMU_ARCH in armv6|armv7|armv7s|armv7k)
# A program linked by the Clang driver as for a device (PIE, libSystem; on armv6 crt1.o of the SDK and
# LC_UNIXTHREAD), in ARM and Thumb mode. The loader binds its imports to the C library image.
for mode in -marm -mthumb; do
  out=$OUT/dyn-print$mode
  "$CLANG_REF" -O2 $mode -fuse-ld="$LD" "$B/tests/selftest/print.c" -o "$out" > "$out.ld.log" 2>&1
  n=$((n+1))
  if [ ! -x "$out" ]; then echo "FAIL dyn-print $mode: does not build"; fail=$((fail+1)); continue; fi
  "$EMU_RUN" $NATIVE_OPT "$out" arg1 > "$out.out" 2> "$out.err"; rc=$?
  [ $rc = 0 ] || { echo "FAIL dyn-print $mode: exit $rc: $(tail -1 "$out.err")"; fail=$((fail+1)); continue; }
  diff -q "$OUT/print.host.out" "$out.out" > /dev/null || { echo "FAIL dyn-print $mode: output differs"; fail=$((fail+1)); }
done;;
esac
# A dylib of its own (Clang, ld64), found through @rpath = @loader_path: initializer, rebased pointers, bound
# imports; and the loader's message when the dylib is missing.
"$CLANG_REF" -O2 -dynamiclib -fuse-ld="$LD" -install_name @rpath/libselfdy.dylib "$B/tests/selftest/dylib-lib.c" \
  -o "$OUT/libselfdy.dylib" > "$OUT/dylib.ld.log" 2>&1 \
  && "$CLANG_REF" -O2 -fuse-ld="$LD" "$B/tests/selftest/dylib-main.c" -L"$OUT" -lselfdy -Wl,-rpath,@loader_path \
  -o "$OUT/dylib-main" >> "$OUT/dylib.ld.log" 2>&1
if [ $EMU_ARCH = arm64_32 ] && [ -x "$OUT/dylib-main" ] && [ "${EMU_PREBUILT:-0}" != 1 ]; then
  # A universal dylib with an arm64 slice: an arm64_32 program loads the arm64_32 slice, as with dyld.
  mv "$OUT/libselfdy.dylib" "$OUT/libselfdy-arm64_32.dylib"
  env -u EMU_TARGET -u EMU_PLATFORM -u EMU_VERSION_MIN EMU_ARCH=arm64 "$CLANG_REF" -O2 -dynamiclib -fuse-ld="$LD" \
    -install_name @rpath/libselfdy.dylib "$B/tests/selftest/dylib-lib.c" -o "$OUT/libselfdy-arm64.dylib" >> "$OUT/dylib.ld.log" 2>&1
  "$LIPO" -create "$OUT/libselfdy-arm64.dylib" "$OUT/libselfdy-arm64_32.dylib" \
    -output "$OUT/libselfdy.dylib" >> "$OUT/dylib.ld.log" 2>&1
fi
n=$((n+2))
if [ ! -x "$OUT/dylib-main" ]; then echo "FAIL dylib: does not build"; fail=$((fail+2))
else
  "$EMU_RUN" $NATIVE_OPT "$OUT/dylib-main" > "$OUT/dylib.out" 2>&1; rc=$?
  [ $rc = 0 ] || { echo "FAIL dylib: exit $rc: $(tail -1 "$OUT/dylib.out")"; fail=$((fail+1)); }
  mkdir -p "$OUT/nodylib" && cp "$OUT/dylib-main" "$OUT/nodylib/"
  "$EMU_RUN" $NATIVE_OPT "$OUT/nodylib/dylib-main" > "$OUT/dylib-missing.out" 2>&1; rc=$?
  [ $rc = 118 ] && grep -q "libselfdy.dylib, which was not found" "$OUT/dylib-missing.out" \
    || { echo "FAIL dylib missing: exit $rc, expected 118: $(tail -1 "$OUT/dylib-missing.out")"; fail=$((fail+1)); }
fi
# The dylibs of /usr/lib that the runtime directory provides (libresolv.9.dylib): a program that imports them.
"$CLANG_REF" -O2 -fuse-ld="$LD" "$B/tests/selftest/dyn-resolv.c" -lresolv -o "$OUT/dyn-resolv" > "$OUT/dyn-resolv.ld.log" 2>&1
n=$((n+1))
if [ ! -x "$OUT/dyn-resolv" ]; then echo "FAIL dyn-resolv: does not build"; fail=$((fail+1))
else
  "$EMU_RUN" $NATIVE_OPT "$OUT/dyn-resolv" > "$OUT/dyn-resolv.out" 2>&1; rc=$?
  [ $rc = 0 ] || { echo "FAIL dyn-resolv: exit $rc: $(tail -1 "$OUT/dyn-resolv.out")"; fail=$((fail+1)); }
fi
# The stand-ins for the libraries that Xcode's ld imports (Objective-C runtime, Foundation, CoreFoundation, CoreAnalytics):
# a program that links the dylibs of the runtime directory by path.
# 32-bit ARM has libobjc only.
if [ -f "$RT/libobjc.A.dylib" ]; then
  XS_LIBS="$RT/libobjc.A.dylib $RT/Foundation $RT/CoreFoundation $RT/CoreAnalytics"; XS_DEF=
  if [ ! -f "$RT/Foundation" ]; then XS_LIBS=$RT/libobjc.A.dylib; XS_DEF=-DLIBOBJC_ONLY; fi
  if [ "${EMU_PREBUILT:-0}" != 1 ]; then
    "$CLANG_REF" -O2 $XS_DEF -fuse-ld="$LD" "$B/tests/selftest/usrlib-stubs.c" $XS_LIBS -o "$OUT/usrlib-stubs" > "$OUT/usrlib-stubs.ld.log" 2>&1
  fi
  if [ -x "$OUT/usrlib-stubs" ] || [ "${EMU_PREBUILT:-0}" != 1 ]; then
    n=$((n+1))
    if [ ! -x "$OUT/usrlib-stubs" ]; then echo "FAIL usrlib-stubs: does not build"; fail=$((fail+1)); else
      "$EMU_RUN" $NATIVE_OPT "$OUT/usrlib-stubs" > "$OUT/usrlib-stubs.out" 2>&1; rc=$?
      [ $rc = 0 ] || { echo "FAIL usrlib-stubs: check $rc failed: $(tail -1 "$OUT/usrlib-stubs.out")"; fail=$((fail+1)); }
    fi
  fi
fi
# libc++ of the runtime directory (built with LIBCXX=1): a C++ program linked against the libc++ of the SDK runs with
# the libc++.1.dylib and libc++abi.dylib of the runtime directory (in ARM and Thumb mode on 32-bit ARM).
if [ -f "$RT/libc++.1.dylib" ] && [ "${EMU_PREBUILT:-0}" != 1 ]; then
  # The DWARF tables only: with compact unwind the linker drops the FDEs, and libunwind of armv7k reads no compact unwind.
  uw=; [ $EMU_ARCH = armv7k ] && uw=-femit-dwarf-unwind=dwarf-only
  for mode in $MODES; do
    m=$mode; [ $m = none ] && m=
    lx=$OUT/libcxx$mode
    n=$((n+1))
    if [ -f "$SDK/usr/include/c++/v1/filesystem" ]; then # the headers and the libc++ stub of the SDK
      "$CLANG_REF" --driver-mode=g++ -O1 -std=c++20 $m $uw -fuse-ld="$LD" "$B/tests/selftest/libcxx.cpp" -o "$lx" > "$lx.ld.log" 2>&1
    else # an old SDK (iOS 11.4 and older): the headers of llvm-project and the dylib of the runtime directory
      "$CLANG_REF" --driver-mode=g++ -O1 -std=c++20 $m $uw -nostdinc++ -nostdlib++ -isystem "$RT/libcxx/config" \
        -isystem "$(ls -d "$TMPDIR"/llvm-project-*/libcxx/include | tail -1)" -fuse-ld="$LD" "$B/tests/selftest/libcxx.cpp" \
        "$RT/libc++.1.dylib" "$RT/libc++abi.dylib" -o "$lx" > "$lx.ld.log" 2>&1
    fi
    if [ ! -x "$lx" ]; then echo "FAIL libcxx $mode: does not build"; fail=$((fail+1)); else
      "$EMU_RUN" $NATIVE_OPT --timeout 120 "$lx" > "$lx.out" 2> "$lx.err"; rc=$?
      if [ $rc != 0 ]; then echo "FAIL libcxx $mode: exit $rc: $(grep FAIL "$lx.out" | tr '\n' ' ')$(tail -1 "$lx.err")"; fail=$((fail+1)); fi
    fi
  done
fi
[ -z "$EMU_ONLY" ] && cxx_threads_check
# zlib of the runtime directory (built with ZLIB=1): a program linked against libz of the SDK runs with libz.1.dylib.
if [ -f "$RT/libz.1.dylib" ] && [ "${EMU_PREBUILT:-0}" != 1 ]; then
  n=$((n+1))
  "$CLANG_REF" -O2 -fuse-ld="$LD" "$B/tests/selftest/zlib.c" -lz -o "$OUT/zlib" > "$OUT/zlib.ld.log" 2>&1
  if [ ! -x "$OUT/zlib" ]; then echo "FAIL zlib: does not build"; fail=$((fail+1)); else
    "$EMU_RUN" $NATIVE_OPT --timeout 120 "$OUT/zlib" > "$OUT/zlib.out" 2> "$OUT/zlib.err"; rc=$?
    [ $rc = 0 ] || { echo "FAIL zlib: check $rc failed: $(tail -1 "$OUT/zlib.err")"; fail=$((fail+1)); }
  fi
fi
# --trace=FILE: the system call log of a small program (Open, Write, Read, Unlink, an error, Exit), in the
# Unicorn run and, with EMU_NATIVE=1, in the --native run. The lines must come in this order.
tm=${MODES%% *}; [ "$tm" = none ] && tm=
"$CLANG_REF" -O2 $tm -c "$B/tests/selftest/trace.c" -o "$OUT/trace.o" 2> "$OUT/trace.cc.log" \
  && "$LINK_STATIC" -o "$OUT/trace" "$OUT/trace.o" 2> "$OUT/trace.ld.log"
n=$((n+1)); rm -f "$OUT/trace.log"
if [ ! -x "$OUT/trace" ]; then echo "FAIL trace: does not build"; fail=$((fail+1))
else
  "$EMU_RUN" $NATIVE_OPT --trace="$OUT/trace.log" "$OUT/trace" "$OUT/trace.tmp" > /dev/null 2> "$OUT/trace.err"; rc=$?
  TRACE_LINES=('^\[1\] OpenWithErrno\("[^"]*"\.*, O_WRONLY\|O_CREAT\|O_TRUNC, 0600\) = [0-9]+$'
    '^\[1\] Write\([0-9]+, 0x[0-9a-f]+, 6\) = 6$' '^\[1\] Close\([0-9]+\) = 0$'
    '^\[1\] OpenWithErrno\("[^"]*"\.*, O_RDONLY, 0\) = [0-9]+$' '^\[1\] Read\([0-9]+, 0x[0-9a-f]+, 16\) = 6$'
    '^\[1\] Unlink\("[^"]*"\.*\) = 0$' '^\[1\] OpenWithErrno\("/no/such/trace-file", O_RDONLY, 0\) = -1 ENOENT \(2\)$'
    '^\[1\] Exit\(7\)$')
  missing=; skip=0
  for pat in "${TRACE_LINES[@]}"; do
    ln=$(tail -n +$((skip+1)) "$OUT/trace.log" 2> /dev/null | grep -n -E -m1 -- "$pat" | cut -d: -f1)
    [ -n "$ln" ] && skip=$((skip+ln)) || { missing=$pat; break; }
  done
  if [ $rc != 7 ]; then echo "FAIL trace: exit $rc, expected 7: $(tail -1 "$OUT/trace.err")"; fail=$((fail+1))
  elif [ -n "$missing" ]; then echo "FAIL trace: no line (in this order) matches $missing, see $OUT/trace.log"; fail=$((fail+1)); fi
fi
# isatty and TIOCGWINSZ (tcgetattr always fails): no terminal for a pipe, and, when script (util-linux) exists, a terminal of the
# size that stty sets in a pseudo-terminal.
tm=${MODES%% *}; [ "$tm" = none ] && tm=
"$CLANG_REF" -O2 $tm -c "$B/tests/selftest/terminal.c" -o "$OUT/terminal.o" 2> "$OUT/terminal.cc.log" \
  && "$LINK_STATIC" -o "$OUT/terminal" "$OUT/terminal.o" 2> "$OUT/terminal.ld.log"
n=$((n+1))
if [ ! -x "$OUT/terminal" ]; then echo "FAIL terminal: does not build"; fail=$((fail+1))
else
  echo | "$EMU_RUN" $NATIVE_OPT "$OUT/terminal" none 2>&1 | cat > "$OUT/terminal.out"; rc=${PIPESTATUS[1]}
  [ $rc = 0 ] || { echo "FAIL terminal: none: check $rc failed"; fail=$((fail+1)); }
  if command -v script > /dev/null && script -q -E never -c true /dev/null > /dev/null 2>&1; then
    n=$((n+1))
    script -q -e -E never -c "stty rows 31 cols 97; $EMU_RUN $NATIVE_OPT $OUT/terminal tty 31 97" /dev/null > "$OUT/terminal.tty.out" 2>&1
    rc=$?
    [ $rc = 0 ] || { echo "FAIL terminal: tty: check $rc failed (see $OUT/terminal.tty.out)"; fail=$((fail+1)); }
  fi
fi
echo "selftest: $n checks, $fail failed"
[ $fail = 0 ]
