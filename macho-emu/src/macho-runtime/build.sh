#!/usr/bin/env bash
# Build crt1.o, libc.a and libhelpers.a with Clang into build/macho-runtime/<variant>.
# libhelpers.a holds the compiler helpers (__udivsi3, __divdi3, ...) built from
# compiler-rt. A GCC test replaces it with libgcc.
set -e
. "$(dirname "$0")/../../env.sh"
# A64: AArch64 code, as arm64 (LP64) and arm64_32 (ILP32, 32-bit pointers and a 32-bit Mach-O file).
# X64: x86_64 (LP64, the simulators and Mac Catalyst); it shares the 64-bit parts of the C library with arm64.
A64=0
case $EMU_ARCH in arm64 | arm64_32) A64=1 ;; esac
X64=0
[ "$EMU_ARCH" = x86_64 ] && {
  X64=1
  A64=1
}
[ -d "$SDK" ] || {
  echo "build.sh: put an SDK of $SDKP with $EMU_ARCH into $EMU_SDK_DIR" >&2
  exit 1
}
# The compiler helpers come from compiler-rt, the unwinder from libunwind, of the version of Clang.
LLVM_SRC=$(llvm_src compiler-rt/lib/builtins libunwind $([ "${LIBCXX:-0}" = 1 ] && echo libcxx libcxxabi libc))
CR=$LLVM_SRC/compiler-rt/lib/builtins
export PATH=$CLANG_DIR:$PATH
[ -x "$LD" ] || ld64_build
O=$RT
rm -rf "$O"
mkdir -p "$O/obj" "$O/hobj"

# Print every compile, archive and link command before it runs.
clang() {
  echo "clang $*"
  command clang "$@"
}
clang++() {
  echo "clang++ $*"
  command clang++ "$@"
}

run() {
  echo "$*"
  "$@"
}

# Compile in parallel, one job per CPU. par starts a command in the background; wait_jobs waits for all
# and stops the build if one of them failed.
J=$(nproc 2>/dev/null || echo 4)
par() {
  while [ "$(jobs -rp | wc -l)" -ge "$J" ]; do
    wait -n || true
  done
  { "$@" || touch "$O/FAILED"; } &
}

wait_jobs() {
  wait
  [ ! -e "$O/FAILED" ] || {
    echo "build.sh: a compile step failed" >&2
    exit 1
  }
}

step() { echo "== $*"; }

echo "build.sh: $EMU_ARCH${EMU_LD_SDK:+ for $EMU_PLATFORM}"
echo "  SDK     $SDK"
echo "  Clang   $CLANG_DIR/clang ($(command clang --version | head -1))"
echo "  ld64    $LD"
echo "  llvm    $LLVM_SRC"
echo "  output  $O"
CF="-target ${EMU_ARCH}-apple-${EMU_OS}${EMU_RT_IOS:-$EMU_VER}${EMU_TSUF} $EMU_CPU -Wno-incompatible-sysroot -isysroot $SDK -O2 -g0 -Wall -fno-common"
# ld64 keeps no compact unwind info in a static executable: Clang has to emit the DWARF tables.
case $EMU_ARCH in
  armv7k) CF="$CF -funwind-tables -femit-dwarf-unwind=always" ;;
  arm64 | arm64_32) CF="$CF -funwind-tables -femit-dwarf-unwind=dwarf-only" ;; # "always" leaves compact unwind alone on arm64
  x86_64) CF="$CF -funwind-tables -femit-dwarf-unwind=dwarf-only" ;;
esac
# The C of the C library goes into the section that a thread is never preempted in (macho-runtime/include/emulibc.h).
CL="$CF -I$B/src/macho-runtime/include -include $B/src/macho-runtime/include/emulibc.h"
step "Start code, system calls and support code of the C library"
CRT=crt1.S
SYS=sys.S
if [ "$EMU_ARCH" = arm64 ]; then
  CRT=crt1-arm64.S
  SYS=sys-arm64.S
fi
if [ $X64 = 1 ]; then
  CRT=crt1-x86_64.S
  SYS=sys-x86_64.S
fi
if [ "$EMU_ARCH" = arm64_32 ]; then
  CRT=crt1-arm64_32.S
  SYS=sys-arm64.S
fi # sys-arm64.S: the same calls, registers and setjmp
par clang $CF -c "$B/src/macho-runtime/crt/$CRT" -o "$O/crt1.o"
par clang $CF -DRAW_EXIT -c "$B/src/macho-runtime/crt/$CRT" -o "$O/crt1-raw.o"
par clang $CF -c "$B/src/macho-runtime/syscalls/$SYS" -o "$O/obj/sys.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/libc/pthread-stubs.c" -o "$O/obj/pthread-stubs.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/libc/mach.c" -o "$O/obj/mach.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/host-info.c" -o "$O/obj/host-info.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/terminal.c" -o "$O/obj/terminal.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/libc/file-info.c" -o "$O/obj/file-info.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/libc/file-extra.c" -o "$O/obj/file-extra.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/blocks/blocks-rt.c" -o "$O/obj/blocks-rt.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/clang/clang-support.c" -o "$O/obj/clang-support.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-posix.c" -o "$O/obj/clang-posix.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-process.c" -o "$O/obj/clang-process.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-time-math.c" -o "$O/obj/clang-time-math.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-unsupported.c" -o "$O/obj/clang-unsupported.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-unsupported-posix.c" -o "$O/obj/clang-unsupported-posix.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/clang-extra.c" -o "$O/obj/clang-extra.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/posix-misc.c" -o "$O/obj/posix-misc.o"
# libdispatch, digests and the other libSystem services of Xcode's ld
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/dispatch.c" -o "$O/obj/dispatch.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/corecrypto.c" -o "$O/obj/corecrypto.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/libc/libsystem-os.c" -o "$O/obj/libsystem-os.o"
if [ "$EMU_ARCH" = armv6 ]; then
  par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/clang/armv6-clang.c" -o "$O/obj/armv6-clang.o"
fi
if [ "$EMU_ARCH$EMU_PLATFORM" = x86_64macos ] || [ "$EMU_ARCH$EMU_PLATFORM" = x86_64macabi ]; then # SDK of macOS
  par clang $CF -c "$B/src/macho-runtime/libc/macos-x86_64.c" -o "$O/obj/macos-x86_64.o"
fi
if [ $A64 = 0 ]; then # the C++ runtime is for the 32-bit ARM programs only
  par clang $CL -ffreestanding -c "$B/src/macho-runtime/cxx/cxx.c" -o "$O/obj/cxx.o"
fi
par clang $CL -ffreestanding -c "$B/src/macho-runtime/tls/tlv.c" -o "$O/obj/tlv.o"
par clang $CL -w -ffreestanding -fno-builtin -c "$B/src/macho-runtime/cxx/cxx-libc64.c" -o "$O/obj/cxx-libc64.o"
if [ $A64 = 1 ]; then
  if [ $X64 = 1 ]; then
    par clang $CF -c "$B/src/macho-runtime/tls/tlv-x86_64.S" -o "$O/obj/tlv-asm.o"
  else
    par clang $CF -c "$B/src/macho-runtime/tls/tlv-arm64.S" -o "$O/obj/tlv-asm.o"
  fi
else
  par clang $CF -c "$B/src/macho-runtime/tls/tlv-arm32.S" -o "$O/obj/tlv-asm.o"
fi
if [ $X64 = 1 ]; then # arm64 and arm64_32 have ___chkstk_darwin in sys-arm64.S
  par clang $CF -c "$B/src/macho-runtime/libc/chkstk-x86_64.S" -o "$O/obj/chkstk.o"
fi
par clang $CL -ffreestanding -c "$B/src/macho-runtime/crt/mod-init.c" -o "$O/obj/mod-init.o"
par clang $CL -ffreestanding -c "$B/src/macho-runtime/dyld/dyld-images.c" -o "$O/obj/dyld-images.o"
par clang $CL -ffreestanding -fno-builtin -c "$B/src/macho-runtime/dyld/dylib-libc.c" -o "$O/obj/dylib-libc.o"
LU=$LLVM_SRC/libunwind
step "Unwinder (libunwind)"
if [ "$EMU_ARCH" = armv7k ]; then
  # armv7k uses DWARF exceptions. libunwind finds the tables through _dyld_find_unwind_sections (macho-runtime/unwind/dyld-unwind.c).
  # Its register save and restore code for ARM is for the EHABI only and is guarded by !__APPLE__: take it for Apple too.
  # The compact unwind code of libunwind has no 32 bit ARM variant, so the tables are DWARF only.
  mkdir -p "$O/unw"
  cp -r "$LU/src" "$O/unw/src"
  sed -i '/define _LIBUNWIND_SUPPORT_COMPACT_UNWIND 1/d' "$O/unw/src/config.h"
  LU_SRC=$O/unw/src
  python3 - "$LU_SRC/AddressSpace.hpp" <<'PY'
import re, sys
t = open(sys.argv[1]).read()
t = re.sub(r'\n[^\n]*compact_unwind_section[^;]*;', '', t)
open(sys.argv[1], 'w').write(t)
PY
  for f in UnwindRegistersSave UnwindRegistersRestore; do
    sed 's/defined(__arm__) && !defined(__APPLE__)/defined(__arm__)/' "$LU/src/$f.S" >"$O/unw/$f.S"
    par clang $CF -I"$LU/src" -I"$LU/include" -c "$O/unw/$f.S" -o "$O/obj/unw-$f.o"
  done
  UF="$CF -w -DNDEBUG -D_LIBUNWIND_IS_NATIVE_ONLY -D_LIBUNWIND_BUILD_ZERO_COST_APIS -fno-exceptions -fno-rtti -I$LU/include -I$LU_SRC"
  par clang $UF -x c -c "$LU_SRC/UnwindLevel1.c" -o "$O/obj/unw-level1.o"
  par clang $UF -x c -c "$LU_SRC/UnwindLevel1-gcc-ext.c" -o "$O/obj/unw-gcc-ext.o"
  par clang++ $UF -std=c++11 -nostdinc++ -c "$LU_SRC/libunwind.cpp" -o "$O/obj/unw-libunwind.o"
  par clang $CF -ffreestanding -c "$B/src/macho-runtime/unwind/dyld-unwind.c" -o "$O/obj/dyld-unwind.o"
  par clang $CF -ffreestanding -c "$B/src/macho-runtime/unwind/unwind-stubs.c" -o "$O/obj/unwind-stubs.o"
  par clang $CF -ffreestanding -c "$CR/gcc_personality_v0.c" -I"$LU/include" -o "$O/obj/gcc-personality.o"
elif [ $A64 = 1 ]; then
  # arm64, arm64_32: LLVM's libunwind (compact unwind and DWARF), for GCC's and Clang's C++ exceptions.
  mkdir -p "$O/unw"
  LU_SRC=$LU/src
  if [ "$EMU_ARCH" = arm64_32 ]; then
    # With 32-bit pointers the unwind cursor is smaller than unw_cursor_t, and a native-only build wants
    # the two to be equal: accept a cursor that fits.
    cp -r "$LU/src" "$O/unw/src"
    LU_SRC=$O/unw/src
    sed -i 's/# define COMP_OP ==/# define COMP_OP <=/' "$LU_SRC/config.h"
    # Registers saved by the DWARF unwinder are 64 bit (x19-x28 hold long long and double too): read 8 bytes
    # for them, although a pointer has 4.
    sed -i 's/^#if __SIZEOF_POINTER__ == 8 || defined(__mips64)$/#if __SIZEOF_POINTER__ == 8 || defined(__mips64) || defined(__aarch64__)/' "$LU_SRC/AddressSpace.hpp"
    grep -q 'defined(__aarch64__)$' "$LU_SRC/AddressSpace.hpp"
    sed -i -e 's/^  static pint_t getSavedRegister(A &addressSpace/  static typename R::reg_t getSavedRegister(A \&addressSpace/' \
      -e 's/^typename A::pint_t DwarfInstructions<A, R>::getSavedRegister(/typename R::reg_t DwarfInstructions<A, R>::getSavedRegister(/' \
      -e 's/return (pint_t)addressSpace.getRegister(cfa + (pint_t)savedReg.value);/return (typename R::reg_t)addressSpace.getRegister(cfa + (pint_t)savedReg.value);/' "$LU_SRC/DwarfInstructions.hpp"
    grep -c 'typename R::reg_t' "$LU_SRC/DwarfInstructions.hpp" >/dev/null
  fi
  for f in UnwindRegistersSave UnwindRegistersRestore; do
    par clang $CF -I"$LU_SRC" -I"$LU/include" -c "$LU_SRC/$f.S" -o "$O/obj/unw-$f.o"
  done
  UF="$CF -w -DNDEBUG -D_LIBUNWIND_IS_NATIVE_ONLY -D_LIBUNWIND_BUILD_ZERO_COST_APIS -fno-exceptions -fno-rtti -I$LU/include -I$LU_SRC"
  par clang $UF -x c -c "$LU_SRC/UnwindLevel1.c" -o "$O/obj/unw-level1.o"
  par clang $UF -x c -c "$LU_SRC/UnwindLevel1-gcc-ext.c" -o "$O/obj/unw-gcc-ext.o"
  par clang++ $UF -std=c++11 -nostdinc++ -c "$LU_SRC/libunwind.cpp" -o "$O/obj/unw-libunwind.o"
  par clang $CF -ffreestanding -c "$B/src/macho-runtime/unwind/dyld-unwind64.c" -o "$O/obj/dyld-unwind64.o"
  par clang $CF -ffreestanding -c "$B/src/macho-runtime/unwind/unwind-stubs.c" -o "$O/obj/unwind-stubs.o"
else
  par clang $CF -marm -w -DNDEBUG -I"$B/src/macho-runtime/fake" -I"$LU/include" -I"$LU/src" -c "$LU/src/Unwind-sjlj.c" -o "$O/obj/unwind-sjlj.o"
fi
mkdir -p "$O/src"
step "C library (macho-runtime/libc/libc.c, one unit per function)"
CTYPE_DEF=-D_EXTERNALIZE_CTYPE_INLINES_
[ "$EMU_ARCH" = armv6 ] && CTYPE_DEF=-D_DONT_USE_CTYPE_INLINE_
units=$(python3 "$B/src/macho-runtime/tools/split-libc.py" "$B/src/macho-runtime/libc/libc.c" "$O/src")
for u in $units; do
  par clang $CL -ffreestanding -fno-builtin -D_FORTIFY_SOURCE=0 $CTYPE_DEF -c "$O/src/$u.c" -o "$O/obj/$u.o"
done
wait_jobs
echo "llvm-ar rcs $O/libc.a $O/obj/*.o"
rm -f "$O/libc.a"
llvm-ar rcs "$O/libc.a" "$O"/obj/*.o
step "Compiler helpers (compiler-rt builtins)"
# compiler-rt: every generic C file that compiles for this target. A file that does not compile is left
# out; its messages stay in hobj/<name>.err.
helper_cc() {
  local b=$1
  shift
  if clang "$@" 2>"$O/hobj/$b.err"; then
    rm -f "$O/hobj/$b.err"
  fi
}
SKIP=" atomic emutls eprintf gcc_personality_v0 clear_cache enable_execute_stack os_version_check cpu_model trampoline_setup apple_versioning int_util fp_mode "
for f in "$CR"/*.c; do
  b=$(basename "$f" .c)
  case "$SKIP" in *" $b "*) continue ;; esac
  case "$b" in *tf* | *ppc* | *x86* | *f80* | *xf* | *ti3* | *float128*)
    # x86_64 has long double (x87) and __int128: their helpers are generic C files. arm64 has __int128 too
    # (__divti3 and the like, which libc++ and Xcode's clang import).
    if [ $X64 = 1 ]; then
      case "$b" in
        *tf* | *ppc* | *float128* | *f80*) continue ;;
      esac
    elif [ "$EMU_ARCH" = arm64 ] || [ "$EMU_ARCH" = arm64_32 ]; then
      case "$b" in
        *ti3*) ;;
        *) continue ;;
      esac
    else
      continue
    fi
    ;;
  esac
  par helper_cc "$b" $CF -ffreestanding -fno-builtin -I"$CR" -c "$f" -o "$O/hobj/$b.o"
done
if [ $X64 = 1 ]; then # the assembler helpers of x86_64 (long double conversions)
  for f in "$CR"/x86_64/*.S; do
    b=x86_64-$(basename "$f" .S)
    case "$b" in *chkstk*) continue ;; esac
    par helper_cc "$b" $CF -I"$CR" -c "$f" -o "$O/hobj/$b.o"
  done
fi
wait_jobs
n=$(ls "$O"/hobj/*.o | wc -l)
skipped=$(for e in "$O"/hobj/*.err; do
  [ -e "$e" ] && basename "$e" .err
done | tr '\n' ' ')
echo "llvm-ar rcs $O/libhelpers.a $O/hobj/*.o"
rm -f "$O/libhelpers.a"
llvm-ar rcs "$O/libhelpers.a" "$O"/hobj/*.o
echo "  libhelpers.a: $n objects; not for this target: $skipped"
step "libsystem (the C library as the image that stands in for libSystem)"
# arm64 only: the C library as a static image at its own address. The loader runs dyld-linked arm64
# programs with it in place of libSystem (src/loader/core/program.cpp): it binds their imports to the
# symbols of this image, which therefore holds all of libc.a.
if [ "$EMU_ARCH" = arm64 ]; then
  par clang $CF -c "$B/src/macho-runtime/dyld/dyld-start-arm64.S" -o "$O/dyld-start.o"
  export SDKROOT=$SDK
  wait_jobs
  run "$LD" -arch arm64 -static -e start_dyn $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" \
    -pagezero_size 0 -image_base 0x200000000 "$O/dyld-start.o" -force_load "$O/libc.a" -u ___udivti3 -u ___divti3 -u ___umodti3 -u ___modti3 "$O/libhelpers.a" \
    -o "$O/libsystem" 2>&1 | grep -v "directory not found for option '-F" || true
fi
# x86_64: the same, with the entry code of dyld-start-x86_64.S.
if [ $X64 = 1 ]; then
  par clang $CF -c "$B/src/macho-runtime/dyld/dyld-start-x86_64.S" -o "$O/dyld-start.o"
  export SDKROOT=$SDK
  wait_jobs
  run "$LD" -arch x86_64 -static -e start_dyn $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" \
    -pagezero_size 0 -image_base 0x200000000 "$O/dyld-start.o" -force_load "$O/libc.a" -u ___udivti3 -u ___divti3 -u ___umodti3 -u ___modti3 "$O/libhelpers.a" \
    -o "$O/libsystem" 2>&1 | grep -v "directory not found for option '-F" || true
fi
# arm64_32: like armv7k, with the entry code of dyld-start-arm64_32.S.
if [ "$EMU_ARCH" = arm64_32 ]; then
  par clang $CF -c "$B/src/macho-runtime/dyld/dyld-start-arm64_32.S" -o "$O/dyld-start.o"
  export SDKROOT=$SDK
  wait_jobs
  run "$LD" -arch arm64_32 -static -e start_dyn $EMU_LD_MIN "$EMU_VER" -syslibroot "$SDK" \
    -pagezero_size 0 -image_base 0x10000000 "$O/dyld-start.o" -force_load "$O/libc.a" -u ___udivti3 -u ___divti3 -u ___umodti3 -u ___modti3 "$O/libhelpers.a" \
    -o "$O/libsystem" 2>&1 | grep -v "directory not found for option '-F" || true
fi
# 32-bit ARM: the same for dyld-linked 32-bit programs.
case $EMU_ARCH in armv6 | armv7 | armv7s | armv7k)
  par clang $CF -c "$B/src/macho-runtime/dyld/dyld-start-arm.S" -o "$O/dyld-start.o"
  export SDKROOT=$SDK
  wait_jobs
  run "$LD" -arch $EMU_ARCH -static -e start_dyn $EMU_LD_MIN "$EMU_VER" -syslibroot "$SDK" \
    -pagezero_size 0 -image_base 0x10000000 "$O/dyld-start.o" -force_load "$O/libc.a" "$O/libhelpers.a" \
    -o "$O/libsystem" 2>&1 | grep -v "directory not found for option '-F" || true
  ;;
esac
step "Dylibs of /usr/lib (the loader finds them in this directory by their file name)"
# dylib_link <file name> <objects>: link $O/<file name> with the install name /usr/lib/<file name>.
dylib_link() {
  local n=$1
  shift
  SDKROOT=$SDK run "$LD" -arch "$EMU_ARCH" -dylib -install_name "/usr/lib/$n" -current_version 1 -compatibility_version 1 \
    $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" ${DYLIB_LD_EXTRA:-} "$@" -lSystem -o "$O/$n" 2>&1 | grep -v "directory not found for option '-F" || true
  [ -f "$O/$n" ] || {
    echo "build.sh: cannot link $n" >&2
    exit 1
  }
}
# dylib_link_as <file name> <install name> <objects>: the same with another install name (frameworks).
dylib_link_as() {
  local n=$1 inst=$2
  shift 2
  SDKROOT=$SDK run "$LD" -arch "$EMU_ARCH" -dylib -install_name "$inst" -current_version 1 -compatibility_version 1 \
    $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" "$@" -lSystem -o "$O/$n" 2>&1 | grep -v "directory not found for option '-F" || true
  [ -f "$O/$n" ] || {
    echo "build.sh: cannot link $n" >&2
    exit 1
  }
}
mkdir -p "$O/usrlib"
run clang $CF -ffreestanding -fvisibility=hidden -c "$B/src/macho-runtime/usrlib/resolv.c" -o "$O/usrlib/resolv.o"
dylib_link libresolv.9.dylib "$O/usrlib/resolv.o"
# The libraries that Xcode's ld imports besides libSystem (usrlib/objc.c): stand-ins that do nothing. Xcode's ld
# is an arm64 macOS program, but the same names serve the programs of every 64-bit variant (arm64, arm64_32, x86_64,
# all platforms). 32-bit ARM gets libobjc only: the other three libraries are the ones that ld imports, and there are
# no 32-bit ARM programs of Xcode's tools; libobjc exists on iOS and watchOS with the same install name.
U=$B/src/macho-runtime/usrlib
run clang $CF -ffreestanding -fvisibility=hidden -c "$U/objc.c" -o "$O/usrlib/objc.o"
dylib_link libobjc.A.dylib "$O/usrlib/objc.o"
if [ $A64 = 1 ]; then
  run clang $CF -ffreestanding -fvisibility=hidden -DFOUNDATION_CLASSES='X(NSJSONSerialization) X(NSString) X(NSNumber)' -c "$U/foundation.c" -o "$O/usrlib/foundation.o"
  dylib_link_as Foundation /System/Library/Frameworks/Foundation.framework/Versions/C/Foundation "$O/usrlib/foundation.o"
  run clang $CF -ffreestanding -fvisibility=hidden -DFOUNDATION_CLASSES='X(NSArray) X(NSDictionary) X(NSInputStream)' -c "$U/foundation.c" -o "$O/usrlib/corefoundation.o"
  dylib_link_as CoreFoundation /System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation "$O/usrlib/corefoundation.o"
  run clang $CF -ffreestanding -fvisibility=hidden -c "$U/coreanalytics.c" -o "$O/usrlib/coreanalytics.o"
  dylib_link_as CoreAnalytics /System/Library/PrivateFrameworks/CoreAnalytics.framework/Versions/A/CoreAnalytics "$O/usrlib/coreanalytics.o"
fi
[ "${ZLIB:-0}" = 1 ] && . "$B/src/macho-runtime/usrlib/build-zlib.sh"
[ "${LIBCXX:-0}" = 1 ] && . "$B/src/macho-runtime/libcxx/build-libcxx.sh"
echo "Done: $O"
