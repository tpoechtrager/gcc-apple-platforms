#!/usr/bin/env bash
# Build the runtime (build/macho-runtime/<variant>) of every architecture and platform whose SDK is in EMU_SDK_DIR (default
# sdks/). A runtime is built again when a file of src/macho-runtime/ or env.sh is newer than its libc.a. The others are
# skipped. The variants run one after the other: build.sh compiles in parallel itself, and its first
# run fetches compiler-rt and builds ld64 into tmp/, which two runs at once must not do.
#   src/macho-runtime/build-all.sh [-f]     -f: build every variant again; V=1 shows the commands
cd "$(dirname "$0")/../.." || exit 1
force=0
[ "$1" = -f ] && force=1
VARIANTS="armv6 armv7 armv7s armv7k arm64_32
arm64:ios arm64:ios-sim arm64:tvos arm64:tvos-sim arm64:watchos arm64:watchos-sim arm64:xros arm64:xros-sim
arm64:macabi arm64:macos
x86_64:ios-sim x86_64:tvos-sim x86_64:watchos-sim x86_64:xros-sim x86_64:macabi x86_64:macos"
mkdir -p tmp
# The first build fetches compiler-rt and libunwind and builds ld64, which takes several minutes. Do it
# here, with a message on the terminal, not hidden in the log of the first variant.
EMU_ARCH=armv7 bash -c '. ./env.sh >/dev/null && llvm_src compiler-rt/lib/builtins libunwind $([ "${LIBCXX:-0}" = 1 ] && echo libcxx libcxxabi libc) >/dev/null &&
  { [ -x "$LD" ] || ld64_build; }' || exit 1
built=
skipped=
nocatalyst=
failed=
for v in $VARIANTS; do
  a=${v%%:*}
  p=
  [ "$v" != "$a" ] && p=${v#*:}
  # env.sh names the runtime directory and the SDK of the variant.
  info=$(EMU_ARCH=$a EMU_PLATFORM=$p bash -c '. ./env.sh >/dev/null && printf "%s\t%s" "$RT" "$SDK"') || {
    failed="$failed $v"
    continue
  }
  rt=${info%%$'\t'*}
  sdk=${info#*$'\t'}
  name=$(basename "$rt")
  if [ ! -d "$sdk" ]; then
    skipped="$skipped $name"
    continue
  fi
  # A macOS SDK without Mac Catalyst (the open source SDK) has no maccatalyst targets in its .tbd files,
  # and ld64 cannot link the runtime against them.
  if [ "$p" = macabi ] && ! grep -q maccatalyst "$sdk/usr/lib/libSystem.tbd" 2>/dev/null; then
    nocatalyst="$nocatalyst $name"
    continue
  fi
  if [ $force = 0 ] && [ -f "$rt/libc.a" ] &&
    [ -z "$(find src/macho-runtime -type f ! -name build-all.sh -newer "$rt/libc.a" -print -quit)" ] &&
    [ ! env.sh -nt "$rt/libc.a" ] && { [ "${LIBCXX:-0}" != 1 ] || [ -f "$rt/libc++.1.dylib" ] || [ "$a" != arm64 -a "$a" != arm64_32 ]; } &&
    { [ "${ZLIB:-0}" != 1 ] || [ -f "$rt/libz.1.dylib" ]; }; then
    continue
  fi
  # V=1: the output of build.sh also goes to the terminal; else only to tmp/<name>.log.
  t0=$SECONDS
  echo "Building the runtime $name (build/macho-runtime/$name, log: tmp/$name.log)"
  if [ "${V:-0}" = 1 ]; then
    EMU_ARCH=$a EMU_PLATFORM=$p src/macho-runtime/build.sh 2>&1 | tee "tmp/$name.log"
  else
    EMU_ARCH=$a EMU_PLATFORM=$p src/macho-runtime/build.sh >"tmp/$name.log" 2>&1
  fi
  if [ "${PIPESTATUS[0]}" = 0 ]; then
    echo "Runtime $name: OK ($((SECONDS - t0)) s)"
    built="$built $name"
  else
    echo "Runtime $name: ERROR, see tmp/$name.log" >&2
    failed="$failed $name"
  fi
done
[ -n "$built" ] && echo "Runtimes built:$built"
[ -n "$skipped" ] && echo "Runtimes without an SDK, skipped:$skipped"
[ -n "$nocatalyst" ] && echo "Runtimes without Mac Catalyst in the SDK, skipped:$nocatalyst"
if [ -n "$failed" ]; then
  echo "Runtimes FAILED:$failed (see tmp/<name>.log)" >&2
  exit 1
fi
exit 0
