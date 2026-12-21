# Shared by the scripts of this directory. Source it.
B=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# CLANG_DIR is the directory of Clang and its LLVM tools, by default that of clang in PATH.
CLANG_DIR=${CLANG_DIR:-$(dirname "$(command -v clang)")}

# G is the GCC source, by default the repository that contains this directory. EMU_SDK_DIR holds
# the unpacked SDKs.
export G=${G:-$(cd "$B/.." && pwd)}
EMU_SDK_DIR=${EMU_SDK_DIR:-$B/sdks}

# The architecture (default armv7) and its default minimum version.
EMU_ARCH=${EMU_ARCH:-armv7}
case $EMU_ARCH in
  armv6) EMU_VER=4.2;;
  armv7k) EMU_VER=2.0;;
  arm64_32) EMU_VER=5.0;;
  arm64|x86_64) EMU_VER=15.0;;
  armv7|armv7s) EMU_VER=6.0;;
  *) echo "env.sh: unknown EMU_ARCH '$EMU_ARCH' (armv6, armv7, armv7s, armv7k, arm64, arm64_32, x86_64)" >&2
     return 1 2>/dev/null || exit 1;;
esac
export EMU_VERSION_MIN=${EMU_VERSION_MIN:-$EMU_VER}
# armv7k and arm64_32 are watchOS architectures: other platform name, other linker option.
if [ "$EMU_ARCH" = armv7k ] || [ "$EMU_ARCH" = arm64_32 ]; then EMU_OS=watchos; EMU_LD_MIN=-watchos_version_min; SDKP=WatchOS
else EMU_OS=ios; EMU_LD_MIN=-ios_version_min; SDKP=iPhoneOS; fi
# arm64 for the other Apple platforms: EMU_PLATFORM=ios-sim|tvos|watchos|xros|tvos-sim|watchos-sim|xros-sim|macabi|macos
# (default ios). EMU_LD_MIN is then "-platform_version <ld64 name>" and EMU_LD_SDK the SDK version
# that follows the minimum version. watchOS is also the platform of armv7k.
EMU_LD_SDK=; EMU_TSUF=; LDP=; EMU_CPU=
# arm64_32 defaults to apple-s4 (ARMv8.3, with the LSE atomics such as casal): the C library and the self tests must
# also run with --native on an ARMv8.0 host.
[ "$EMU_ARCH" = arm64_32 ] && EMU_CPU=-mcpu=generic
# x86_64 exists for the simulators, Mac Catalyst and macOS only: its default is ios-sim.
if [ "$EMU_ARCH" = x86_64 ]; then EMU_PLATFORM=${EMU_PLATFORM:-ios-sim}; else EMU_PLATFORM=${EMU_PLATFORM:-ios}; fi
case $EMU_ARCH in x86_64) case $EMU_PLATFORM in ios-sim|tvos-sim|watchos-sim|xros-sim|macabi|macos) ;;
  *) echo "env.sh: x86_64 runs for EMU_PLATFORM=ios-sim, tvos-sim, watchos-sim, xros-sim, macabi or macos, not $EMU_PLATFORM" >&2; return 2 2>/dev/null || exit 2;; esac;; esac
if { [ "$EMU_ARCH" = arm64 ] && [ "$EMU_PLATFORM" != ios ]; } || [ "$EMU_ARCH" = x86_64 ]; then
  TSUF=
  case $EMU_PLATFORM in
    ios-sim)     SDKP=iPhoneSimulator;  EMU_OS=ios;     EMU_VER=15.0; LDP=ios-simulator; TSUF=-simulator;;
    tvos)        SDKP=AppleTVOS;        EMU_OS=tvos;    EMU_VER=15.0; LDP=tvos;;
    tvos-sim)    SDKP=AppleTVSimulator; EMU_OS=tvos;    EMU_VER=15.0; LDP=tvos-simulator; TSUF=-simulator;;
    watchos)     SDKP=WatchOS;          EMU_OS=watchos; EMU_VER=26.0; LDP=watchos;;
    watchos-sim) SDKP=WatchSimulator;   EMU_OS=watchos; EMU_VER=26.0; LDP=watchos-simulator; TSUF=-simulator;;
    xros)        SDKP=XROS;             EMU_OS=xros;    EMU_VER=1.0;  LDP=xros;;
    xros-sim)    SDKP=XRSimulator;      EMU_OS=xros;    EMU_VER=1.0;  LDP=xros-simulator; TSUF=-simulator;;
    macos)       SDKP=MacOSX;           EMU_OS=macos;   EMU_VER=12.0; LDP=macos;
                 [ "$EMU_ARCH" = arm64 ] && EMU_CPU=-mcpu=generic;;   # not apple-m1: the C library must run on ARMv8.0 (--native)
    macabi)      SDKP=MacOSX;           EMU_OS=ios;     EMU_VER=15.0; LDP=mac-catalyst; TSUF=-macabi;;
    *) echo "env.sh: unknown EMU_PLATFORM $EMU_PLATFORM" >&2; return 2 2>/dev/null || exit 2;;
  esac
  export EMU_VERSION_MIN=$EMU_VER
  EMU_LD_MIN="-platform_version $LDP"
  EMU_TSUF=$TSUF; EMU_TARGET=$EMU_ARCH-apple-$EMU_OS$EMU_VER$TSUF
fi
# The SDK: the newest one in EMU_SDK_DIR of the platform whose libSystem has the architecture.
if SDK_FOUND=$(python3 "$B/src/macho-runtime/tools/find-sdk.py" "$EMU_SDK_DIR" "$SDKP" "$EMU_ARCH"); then
  SDK=${SDK_FOUND%%$'\t'*}; SDK_VERSION=${SDK_FOUND#*$'\t'}
  [ -n "$LDP" ] && EMU_LD_SDK=$SDK_VERSION
else
  SDK=$EMU_SDK_DIR/no-$SDKP-SDK-for-$EMU_ARCH
fi
export EMU_CPU
export EMU_OS EMU_LD_MIN EMU_LD_SDK EMU_PLATFORM EMU_TSUF
RT=$B/build/macho-runtime/$EMU_ARCH
[ "$EMU_ARCH" = arm64 ] && [ "$EMU_PLATFORM" != ios ] && RT=$B/build/macho-runtime/arm64-$EMU_PLATFORM
[ "$EMU_ARCH" = x86_64 ] && [ "$EMU_PLATFORM" != ios-sim ] && RT=$B/build/macho-runtime/x86_64-$EMU_PLATFORM
if [ "$EMU_ARCH" != armv7 ]; then
  export EMU_TARGET=${EMU_TARGET:-$EMU_ARCH-apple-$EMU_OS$EMU_VER}
fi
export EMU_ARCH
export TMPDIR=${EMU_TMP:-$B/tmp}
mkdir -p "$TMPDIR"

# ld64: LD64=<path>; else ld64 of cctools-port in TMPDIR/cctools once it is built; else the ld of xcrun
# (OSXCross with the stable or latest flavor) if it is ld64 with TAPI support and EMU_ARCH; else
# src/macho-runtime/build.sh builds ld64 into TMPDIR/cctools on its first run (ld64_build). lld (ld64.lld,
# the llvm flavor of OSXCross) cannot link static programs or 32-bit ARM, and Apple's ld-prime (Xcode's ld) is not used here.
ld64_usable() { # path; sets LD64_WHY when it is not usable
  local v
  v=$("$1" -v 2>&1)
  case $v in
    *lld*) LD64_WHY="is lld"; return 1;;
    *"PROJECT:ld64-"[0-9]*) ;;
    *) LD64_WHY="is not ld64"; return 1;;
  esac
  case $v in *"TAPI support using"*) ;; *) LD64_WHY="has no TAPI support (cannot read the .tbd stubs of the SDKs)"; return 1;; esac
  echo "$v" | grep "configured to support archs:" | grep -qw -- "$EMU_ARCH" \
    || { LD64_WHY="does not support $EMU_ARCH"; return 1; }
}
LIPO=$CLANG_DIR/llvm-lipo   # not lipo of cctools-port: ld64 may come from elsewhere
LD=$TMPDIR/cctools/bin/ld
if [ -n "${LD64:-}" ]; then
  ld64_usable "$LD64" || { echo "env.sh: LD64=$LD64 $LD64_WHY" >&2; return 1 2>/dev/null || exit 1; }
  LD=$LD64
elif [ ! -x "$LD" ] && XCRUN_LD=$(xcrun -f ld 2>/dev/null); then
  if ld64_usable "$XCRUN_LD"; then LD=$XCRUN_LD
  else echo "env.sh: the ld of xcrun ($XCRUN_LD) $LD64_WHY; ld64 is built into $TMPDIR/cctools" >&2; fi
fi

# ld64_build: build libtapi and cctools-port into TMPDIR/cctools, as the stable flavor of OSXCross
# does. ld64 needs libtapi to read the .tbd stubs of the SDKs.
ld64_build() {
  local d=$TMPDIR/cctools j
  j=$(nproc 2>/dev/null || echo 4)
  echo "Building ld64 (libtapi 1300.6.5, cctools-port 986-ld64-711) into $d; log: $d.log" >&2
  rm -rf "$d"; mkdir -p "$d/src"
  (
    set -e
    git -c advice.detachedHead=false clone -q --depth 1 --branch 1300.6.5 \
      https://github.com/tpoechtrager/apple-libtapi.git "$d/src/libtapi"
    git -c advice.detachedHead=false clone -q --depth 1 --branch 986-ld64-711 \
      https://github.com/tpoechtrager/cctools-port.git "$d/src/cctools-port"
    cd "$d/src/libtapi"
    INSTALLPREFIX=$d JOBS=$j ./build.sh
    ./install.sh
    cd "$d/src/cctools-port/cctools"
    ./configure --prefix="$d" --with-libtapi="$d" --target=arm64-apple-darwin --program-prefix=
    make -j"$j" PROGRAM_PREFIX=
    make install PROGRAM_PREFIX=
  ) 2>&1 | if [ "${V:-0}" = 1 ]; then tee "$d.log" >&2; else cat > "$d.log"; fi
  [ "${PIPESTATUS[0]}" = 0 ] || { tail -20 "$d.log" >&2; echo "ld64_build: failed, see $d.log" >&2; return 1; }
  rm -rf "$d/src"
}

# llvm_src <dir>...: print the llvm-project checkout of the version of the Clang in CLANG_DIR, with the
# given directories. The first call clones the release tag into TMPDIR, with only these directories.
# A clone whose checkout was interrupted has a .git but misses files, and sparse-checkout add does not
# bring them back: such a checkout is cloned again.
llvm_src() {
  local v d try
  v=$("$CLANG_DIR/clang" --version | sed -n 's/.*clang version \([0-9][0-9.]*\).*/\1/p' | head -1)
  [ -n "$v" ] || { echo "llvm_src: cannot read the version of $CLANG_DIR/clang" >&2; return 1; }
  d=$TMPDIR/llvm-project-$v
  for try in 1 2; do
    if [ ! -d "$d/.git" ]; then
      echo "Fetching $* of llvm-project $v into $d" >&2
      git -c advice.detachedHead=false clone $([ "${V:-0}" = 1 ] || echo -q) --depth 1 --filter=blob:none --sparse --branch "llvmorg-$v" \
        https://github.com/llvm/llvm-project.git "$d" >&2 \
        || { rm -rf "$d"; echo "llvm_src: cannot clone the tag llvmorg-$v of llvm-project" >&2; return 1; }
    fi
    if git -C "$d" sparse-checkout add "$@" >&2 && git -C "$d" diff --quiet HEAD -- "$@"; then
      echo "$d"
      return 0
    fi
    echo "llvm_src: $d is incomplete, removing it" >&2
    rm -rf "$d"
  done
  return 1
}
