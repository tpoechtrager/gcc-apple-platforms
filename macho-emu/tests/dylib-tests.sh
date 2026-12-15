#!/usr/bin/env bash
# Dynamic libraries in the emulator: C++ programs that GCC links against libstdc++.6.dylib (and C programs against
# libgcc_s.1.1.dylib) run with the dylibs of GCC's install directory, and give the same output and exit status
# as the same program linked statically. Run: EMU_ARCH=arm64 tests/dylib-tests.sh [test ...]
#
# EMU_ARCH, EMU_PLATFORM as for selftest.sh. GCC_TARGET is the directory of the cross GCC installs
# (tests/gcc-16.2/target: bin/, SDKs/, gcc-<platform>/), GCC_ARM_WATCH the directory with gcc-armv7k and gcc-arm64_32
# (tests/clang-emu). Tests: exception iostream vector thread threads cthreads (std::thread, std::mutex, condition variables, atomics) (the examples of the report on shared libraries),
# eh-user tls (own types, thread-local variables), mylib (a dylib of its own, found through @rpath),
# tlv (native thread-local variables of a dylib, Clang), gcc-s (libgcc_s as a dylib), loader (symbol lookup,
# load order and limits of the loader, tests/dylibs/loader), utime (utimensat). Without arguments all of them.
. "$(dirname "$0")/../env.sh"
# EMU_RUN is the loader to test (default emu-run); a relative path is relative to the directory of
# macho-emu.
EMU_RUN=${EMU_RUN:-emu-run}; case $EMU_RUN in /*) ;; *) EMU_RUN=$B/$EMU_RUN;; esac
T=${GCC_TARGET:-$HOME/dev/oc-implementations/tests/gcc-16.2/target}
CE=${GCC_ARM_WATCH:-$HOME/dev/oc-implementations/tests/clang-emu}
S=$B/tests/dylibs
OUT=${DYLIB_TESTS_OUT:-$TMPDIR/dylib-tests-$EMU_ARCH$([ $EMU_ARCH = arm64 -o $EMU_ARCH = x86_64 ] && echo -$EMU_PLATFORM)}
rm -rf "$OUT"; mkdir -p "$OUT"
export PATH=$T/bin:$PATH
PLAT=; { [ $EMU_ARCH = arm64 ] || [ $EMU_ARCH = x86_64 ]; } && case $EMU_PLATFORM in ios) PLAT=ios;; ios-sim) PLAT=ios-simulator;; macabi) PLAT=ios-macabi;; tvos-sim) PLAT=tvos-simulator;;
  watchos-sim) PLAT=watchos-simulator;; xros-sim) PLAT=xros-simulator;; *) PLAT=$EMU_PLATFORM;; esac
DIRECT=
case $EMU_ARCH in
  arm64) CXX=arm64-apple-$PLAT-g++; CC=arm64-apple-$PLAT-gcc; LIB=$T/gcc-$PLAT/aarch64-apple-darwin27.3/lib;;
  x86_64) CXX=x86_64-apple-$PLAT-g++; CC=x86_64-apple-$PLAT-gcc; LIB=$T/gcc-$PLAT/x86_64-apple-darwin27.3/lib;;
  armv7) CXX=armv7-apple-ios-g++; CC=armv7-apple-ios-gcc; LIB=$T/gcc-ios/arm-apple-darwin27.3/lib;;
  # armv7s: libstdc++ is in armv7s/, libgcc_s is one fat file (armv7 and armv7s) in the directory above
  armv7s) CXX=armv7s-apple-ios-g++; CC=armv7s-apple-ios-gcc; LIB=$T/gcc-ios/arm-apple-darwin27.3/lib/armv7s; LIBGCC=$T/gcc-ios/arm-apple-darwin27.3/lib;;
  armv6) CXX=armv6-apple-ios-g++; CC=armv6-apple-ios-gcc; LIB=$T/gcc-ios/armv6-apple-darwin27.3/lib;;
  armv7k|arm64_32) DIRECT="-isysroot $SDK -mwatchos-version-min=$EMU_VERSION_MIN"
    CXX=$CE/gcc-$EMU_ARCH/bin/$EMU_ARCH-apple-darwin27.3-g++; CC=$CE/gcc-$EMU_ARCH/bin/$EMU_ARCH-apple-darwin27.3-gcc
    LIB=$CE/gcc-$EMU_ARCH/$EMU_ARCH-apple-darwin27.3/lib;;
  *) echo "dylib-tests.sh: no compiler known for $EMU_ARCH" >&2; exit 2;;
esac
LIBGCC=${LIBGCC:-$LIB}
[ -e "$LIB/libstdc++.6.dylib" ] || { echo "dylib-tests.sh: no libstdc++.6.dylib in $LIB" >&2; exit 2; }
# The static variant of a program: the wrapper links libstdc++ and libgcc statically by default,
# a direct driver needs the options.
if [ -n "$DIRECT" ]; then STATIC="-static-libstdc++ -static-libgcc"; else STATIC=; fi
build() { # static|dynamic compiler output sources... [flags]
  local mode=$1 cc=$2; shift 2
  if [ "$mode" = dynamic ]; then OSXCROSS_GCC_NO_STATIC_RUNTIME=1 "$cc" $DIRECT -O2 "$@"
  else "$cc" $DIRECT $STATIC -O2 "$@"; fi
}
fail=0; n=0
ok() { n=$((n+1)); if [ "$VERBOSE" = 1 ]; then echo "ok   $*"; fi; }
bad() { n=$((n+1)); fail=$((fail+1)); echo "FAIL $*"; }
EMU="$EMU_RUN --timeout 120 --lib-dir $LIB --lib-dir $LIBGCC"
# Run the program, keep stdout (and stderr) in <out>.out, the exit status in <out>.rc.
run() { local prog=$1; shift; $EMU "$@" "$prog" > "$prog.out" 2>&1; echo $? > "$prog.rc"; }
same() { # test: static and dynamic give the same output and exit status
  local t=$1
  if cmp -s "$OUT/s-$t.out" "$OUT/d-$t.out" && [ "$(cat "$OUT/s-$t.rc")" = "$(cat "$OUT/d-$t.rc")" ]; then ok "$t (exit $(cat "$OUT/d-$t.rc"))"
  else bad "$t: static exit $(cat "$OUT/s-$t.rc"), dynamic exit $(cat "$OUT/d-$t.rc")"; diff "$OUT/s-$t.out" "$OUT/d-$t.out" | head -5; fi
}
[ "$1" = -v ] && { VERBOSE=1; shift; }
TESTS=${*:-exception iostream vector thread threads cthreads eh-user tls mylib tlv gcc-s loader utime}
for t in $TESTS; do
  case $t in
  mylib)
    D=$OUT/mylib; mkdir -p $D
    # The dylib needs libstdc++ from LIB: its own rpath is not set, the emulator's --lib-dir serves.
    build dynamic $CXX -dynamiclib -install_name @rpath/libmylib.dylib "$S/mylib/mylib.cc" -o $D/libmylib.dylib > $D/build.log 2>&1 \
      && build dynamic $CXX "$S/mylib/main.cc" -L$D -lmylib -Wl,-rpath,@loader_path -o $D/main >> $D/build.log 2>&1
    if [ ! -x $D/main ]; then bad "mylib: does not build (see $D/build.log)"; continue; fi
    $EMU $D/main > $D/out 2>&1; rc=$?
    if [ $rc = 0 ] && cmp -s $D/out "$S/mylib/expected.txt"; then ok "mylib (@rpath to @loader_path)"; else bad "mylib: exit $rc"; diff $D/out "$S/mylib/expected.txt" | head -5; fi
    # The same from another directory, found only through the search directory option.
    mkdir -p $D/lib2 && cp $D/libmylib.dylib $D/lib2/ && D2=$OUT/mylib2 && mkdir -p $D2 \
      && build dynamic $CXX "$S/mylib/main.cc" -L$D/lib2 -lmylib -o $D2/main >> $D/build.log 2>&1
    $EMU_RUN --timeout 120 --lib-dir $LIB --lib-dir $D/lib2 $D2/main > $D2/out 2>&1; rc=$?
    if [ $rc = 0 ] && cmp -s $D2/out "$S/mylib/expected.txt"; then ok "mylib (--lib-dir)"; else bad "mylib --lib-dir: exit $rc"; fi
    # Without the directory the loader says what is missing.
    $EMU_RUN --timeout 120 $D2/main > $D2/miss.out 2>&1; rc=$?
    if [ $rc = 118 ] && grep -q "libmylib.dylib, which was not found" $D2/miss.out; then ok "mylib not found (exit 118)"; else bad "mylib: missing dylib gave exit $rc"; fi
    # A dylib of another 32-bit ARM architecture than the program is refused: armv7 for armv6 and armv7k,
    # armv7k for armv7 and armv7s (cpusubtype at offset 8 of the header).
    case $EMU_ARCH in
      armv6|armv7k) sub='\x09' other=armv7;;
      armv7|armv7s) sub='\x0c' other=armv7k;;
      *) sub=;;
    esac
    if [ -n "$sub" ]; then
      mkdir -p $D/lib3 && cp $D/libmylib.dylib $D/lib3/ && printf "$sub" | dd of=$D/lib3/libmylib.dylib bs=1 seek=8 conv=notrunc 2> /dev/null
      $EMU_RUN --timeout 120 --lib-dir $LIB --lib-dir $D/lib3 $D2/main > $D2/arch.out 2>&1; rc=$?
      if [ $rc = 118 ] && grep -q "a dylib for $other" $D2/arch.out; then ok "mylib for $other refused (exit 118)"; else bad "mylib for $other: exit $rc: $(head -2 $D2/arch.out)"; fi
    fi
    continue;;
  loader)
    # Symbol lookup, load order and limits of the loader, with dylibs of tests/dylibs/loader.
    D=$OUT/loader; L=$S/loader; mkdir -p $D/lib $D/run
    lib() { # name flags...: a dylib with the install name @rpath/lib<name>.dylib
      local name=$1; shift
      build dynamic $CC -dynamiclib -install_name @rpath/lib$name.dylib "$L/lib.c" "$@" >> $D/build.log 2>&1
    }
    prog() { # name source flags...
      local name=$1 src=$2; shift 2
      build dynamic $CC "$L/$src" -L$D/lib "$@" -o $D/$name >> $D/build.log 2>&1
    }
    LEMU="$EMU --lib-dir $D/run"
    : > $D/build.log
    # Dylib ordinals: foo of libx does not come from liby when libx lacks it.
    lib x -DFOO=1 -o $D/lib/libx.dylib && lib y -DFOO=2 -DBAR -o $D/lib/liby.dylib && prog ord ord.c -lx -ly \
      && lib x -o $D/run/libx.dylib && cp $D/lib/liby.dylib $D/run/
    if [ -x $D/ord ]; then
      $LEMU $D/ord > $D/ord.out 2>&1; rc=$?
      if [ $rc = 118 ] && grep -q "undefined symbol _foo" $D/ord.out; then ok "loader: no flat lookup for a dylib ordinal (exit 118)"; else bad "loader ord: exit $rc: $(head -2 $D/ord.out)"; fi
    else bad "loader ord: does not build (see $D/build.log)"; fi
    # Addends: a negative one, and weak imports with an addend that are missing.
    lib w -DARR -o $D/lib/libw.dylib && prog addend addend.c -lw
    if [ -x $D/addend ]; then
      cp $D/lib/libw.dylib $D/run/
      out=$($LEMU $D/addend 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = "1 1" ] && ok "loader: bind with a negative addend" || bad "loader addend: exit $rc: $out"
      lib w -o $D/run/libw.dylib
      out=$($LEMU $D/addend 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = "null null" ] && ok "loader: missing weak imports with an addend are 0" || bad "loader addend missing: exit $rc: $out"
    else bad "loader addend: does not build (see $D/build.log)"; fi
    # ld64 writes the addends as int64_t (imports format 3), ld64.lld as int32_t (format 2) when they fit.
    if [ $EMU_ARCH = arm64 ]; then
      mkdir -p $D/lld && "$B/tests/clang-ref" -O2 -fuse-ld=lld -dynamiclib -install_name @rpath/libw.dylib -DARR "$L/lib.c" -o $D/lld/libw.dylib >> $D/build.log 2>&1 \
        && "$B/tests/clang-ref" -O2 -fuse-ld=lld -Wl,-fixup_chains "$L/addend.c" -L$D/lld -lw -o $D/lld/addend >> $D/build.log 2>&1
      if [ -x $D/lld/addend ] && llvm-objdump --macho --chained-fixups $D/lld/addend | grep -q "imports_format = 2"; then
        out=$($EMU_RUN --timeout 60 --lib-dir $D/lld $D/lld/addend 2>&1); rc=$?
        [ $rc = 0 ] && [ "$out" = "1 1" ] && ok "loader: negative addend in chained imports format 2" || bad "loader addend (lld): exit $rc: $out"
      else bad "loader addend (lld): does not build with chained imports format 2 (see $D/build.log)"; fi
    fi
    # A weakly linked dylib that is missing: its imports are 0.
    lib z -DZFN -o $D/lib/libz.dylib && prog wdylib wdylib.c -Wl,-weak-lz
    if [ -x $D/wdylib ]; then
      out=$($LEMU $D/wdylib 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = "no zfn" ] && ok "loader: imports of a missing weak dylib are 0" || bad "loader wdylib: exit $rc: $out"
    else bad "loader wdylib: does not build (see $D/build.log)"; fi
    # Weak coalescing: the strong definition of a later dylib wins over the weak one of the first.
    lib weak -DCOAL_WEAK -o $D/lib/libweak.dylib && lib strong -DCOAL_STRONG -o $D/lib/libstrong.dylib \
      && prog coal coal.c -lweak -lstrong && cp $D/lib/libweak.dylib $D/lib/libstrong.dylib $D/run/
    if [ -x $D/coal ]; then
      out=$($LEMU $D/coal 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = 2 ] && ok "loader: a strong definition wins over a weak one" || bad "loader coal: exit $rc: $out"
    else bad "loader coal: does not build (see $D/build.log)"; fi
    # Load order: all dependencies of an image before those of its dependencies.
    lib c -DDEF=c -o $D/lib/libc.dylib && lib a -DCALLS_C -L$D/lib -lc -o $D/lib/liba.dylib && lib b -DDEF=b -o $D/lib/libb.dylib \
      && prog order order.c -la -lb && cp $D/lib/liba.dylib $D/lib/libb.dylib $D/lib/libc.dylib $D/run/
    if [ -x $D/order ]; then
      out=$($LEMU $D/order 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = "liba.dylib libb.dylib libc.dylib" ] && ok "loader: load order" || bad "loader order: exit $rc: $out"
    else bad "loader order: does not build (see $D/build.log)"; fi
    # Re-exports in a cycle: libq re-exports libp, libp re-exports libq.
    lib p -DDEF=p -DPMISSING -o $D/lib/libp.dylib && lib q -DDEF=q -L$D/lib -Wl,-reexport-lp -o $D/lib/libq.dylib \
      && prog cycle cycle.c -lp && lib p -DDEF=p -L$D/lib -Wl,-reexport-lq -o $D/run/libp.dylib && cp $D/lib/libq.dylib $D/run/
    if [ -x $D/cycle ] && [ -e $D/run/libp.dylib ]; then
      out=$($LEMU $D/cycle 2>&1); rc=$?
      [ $rc = 0 ] && [ "$out" = "1 no pmissing" ] && ok "loader: re-exports in a cycle" || bad "loader cycle: exit $rc: $(echo "$out" | tail -2)"
    else bad "loader cycle: does not build (see $D/build.log)"; fi
    # 14 and 15 dylibs (the old limit was 14; the runtime tables hold 256 entries now).
    libs=; for i in $(seq 15); do lib m$i -DDEF=f$i -o $D/run/libm$i.dylib; libs="$libs -lm$i"; done
    build dynamic $CC "$L/many.c" -DN=14 -L$D/run ${libs% -lm15} -o $D/many14 >> $D/build.log 2>&1
    build dynamic $CC "$L/many.c" -DN=15 -L$D/run $libs -o $D/many15 >> $D/build.log 2>&1
    if [ -x $D/many14 ] && [ -x $D/many15 ]; then
      $LEMU $D/many14 > $D/many14.out 2>&1; rc=$?
      [ $rc = 0 ] && ok "loader: 14 dylibs" || bad "loader many14: exit $rc: $(head -2 $D/many14.out)"
      $LEMU $D/many15 > $D/many15.out 2>&1; rc=$?
      [ $rc = 0 ] && ok "loader: 15 dylibs" || bad "loader many15: exit $rc: $(head -2 $D/many15.out)"
    else bad "loader many: does not build (see $D/build.log)"; fi
    continue;;
  utime)
    # utimensat with Darwin's UTIME_NOW and UTIME_OMIT (macho-runtime/dylib-libc.c).
    build dynamic $CC "$S/loader/utime.c" -o "$OUT/d-utime" > "$OUT/d-utime.build.log" 2>&1
    # The old SDK of armv6 has no utimensat.
    if [ ! -x "$OUT/d-utime" ] && grep -q "_utimensat" "$OUT/d-utime.build.log"; then echo "skip utime: the SDK has no utimensat"; continue; fi
    if [ ! -x "$OUT/d-utime" ]; then bad "utime: does not build (see $OUT/d-utime.build.log)"; continue; fi
    : > "$OUT/utime.file"
    out=$($EMU "$OUT/d-utime" "$OUT/utime.file" 2>&1); rc=$?
    [ $rc = 0 ] && [ "$out" = "1 1 1" ] && ok "utime (UTIME_OMIT, UTIME_NOW)" || bad "utime: exit $rc: $out"
    continue;;
  tlv)
    # Native thread-local variables (Clang, arm64 and arm64_32 only: the others have no __thread) in a dylib and in the program.
    case $EMU_ARCH in arm64|arm64_32) ;; *) continue;; esac
    D=$OUT/tlv; mkdir -p $D
    "$B/tests/clang-ref" -O2 -dynamiclib -fuse-ld="$LD" -install_name @rpath/libtlv.dylib "$S/tlv-lib.c" -o $D/libtlv.dylib > $D/build.log 2>&1 \
      && "$B/tests/clang-ref" -O2 -fuse-ld="$LD" "$S/tlv-main.c" -L$D -ltlv -Wl,-rpath,@loader_path -o $D/main >> $D/build.log 2>&1
    if [ ! -x $D/main ]; then bad "tlv: does not build (see $D/build.log)"; continue; fi
    $EMU_RUN --timeout 60 $D/main > $D/out 2>&1; rc=$?
    if [ $rc = 0 ] && [ "$(cat $D/out)" = "13 8 11 tls in a dylib" ]; then ok "tlv (native thread-local variables of a dylib)"; else bad "tlv: exit $rc: $(head -2 $D/out)"; fi
    continue;;
  gcc-s)
    # Real libgcc_s (compiler helpers, emulated TLS) is linked and loaded; the stand-in is not used for these.
    build dynamic $CC "$S/gcc-s.c" "$LIBGCC/libgcc_s.1.1.dylib" -o "$OUT/d-gcc-s" > "$OUT/d-gcc-s.build.log" 2>&1
    build static $CC "$S/gcc-s.c" -o "$OUT/s-gcc-s" > "$OUT/s-gcc-s.build.log" 2>&1
    if [ ! -x "$OUT/d-gcc-s" ] || [ ! -x "$OUT/s-gcc-s" ]; then bad "gcc-s: does not build"; continue; fi
    if ! llvm-otool -L "$OUT/d-gcc-s" | grep -q libgcc_s; then bad "gcc-s: the program does not link libgcc_s"; continue; fi
    run "$OUT/s-gcc-s"; run "$OUT/d-gcc-s"
    # the real libgcc_s is found through --lib-dir; without it the stand-in cannot do __modti3
    $EMU_RUN --timeout 120 "$OUT/d-gcc-s" > "$OUT/d-gcc-s.nolib" 2>&1; rc=$?
    if [ $rc = 118 ] && grep -q "undefined symbol ___mod" "$OUT/d-gcc-s.nolib"; then ok "gcc-s without the dylib: the stand-in lacks __modti3 or __moddi3 (exit 118)"; else bad "gcc-s without the dylib: exit $rc"; fi
    same gcc-s;;
  cthreads)
    # The C programs of tests/selftest/thr-*.c built by GCC (libgcc_s as a dylib or linked statically): exit 0.
    for p in mutex cond barrier cas join tls fp; do
      for mode in static dynamic; do
        build $mode $CC "$B/tests/selftest/thr-$p.c" -o "$OUT/$mode-thr-$p" > "$OUT/$mode-thr-$p.build.log" 2>&1
        if [ ! -x "$OUT/$mode-thr-$p" ]; then bad "cthreads $p ($mode): does not build"; continue; fi
        run "$OUT/$mode-thr-$p"
        [ "$(cat "$OUT/$mode-thr-$p.rc")" = 0 ] && ok "cthreads $p ($mode)" || bad "cthreads $p ($mode): exit $(cat "$OUT/$mode-thr-$p.rc"): $(tail -1 "$OUT/$mode-thr-$p.out")"
      done
    done;;
  *)
    src=$S/$t.cc
    build static $CXX "$src" -o "$OUT/s-$t" > "$OUT/s-$t.build.log" 2>&1
    build dynamic $CXX "$src" -o "$OUT/d-$t" > "$OUT/d-$t.build.log" 2>&1
    if [ ! -x "$OUT/s-$t" ] || [ ! -x "$OUT/d-$t" ]; then bad "$t: does not build (see $OUT/$t.build.log)"; continue; fi
    llvm-otool -L "$OUT/d-$t" | grep -q "libstdc++" || { bad "$t: the dynamic program does not link libstdc++.6.dylib"; continue; }
    run "$OUT/s-$t"; run "$OUT/d-$t"
    same $t
    # Programs with a known result also have to give it: exit 0 (eh-user: the terminate handler exits with 5).
    want=0; [ $t = eh-user ] && want=5; [ $t = tls ] && want=0
    [ "$(cat "$OUT/d-$t.rc")" = $want ] || bad "$t: exit $(cat "$OUT/d-$t.rc"), expected $want"
    # The host compiler gives the reference output of the programs that print and do not depend on the target.
    if [ $t = eh-user ] || [ $t = tls ] || [ $t = threads ]; then
      if ${HOSTCXX:-c++} -O2 "$src" -o "$OUT/h-$t" 2> /dev/null; then
        "$OUT/h-$t" > "$OUT/h-$t.out" 2>&1
        cmp -s "$OUT/h-$t.out" "$OUT/d-$t.out" && ok "$t matches the host" || { bad "$t differs from the host"; diff "$OUT/h-$t.out" "$OUT/d-$t.out" | head -5; }
      fi
    fi;;
  esac
done
echo "dylib-tests ($EMU_ARCH${PLAT:+ $PLAT}): $n checks, $fail failed"
[ $fail = 0 ]
