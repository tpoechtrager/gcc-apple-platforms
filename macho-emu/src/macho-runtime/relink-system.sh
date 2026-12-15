#!/usr/bin/env bash
# relink-system.sh: after a change of macho-runtime/cxx/cxx-libc64.c only: compile it again into libc.a of the
# current platform (EMU_ARCH=arm64, EMU_PLATFORM) and link libsystem again.
set -e
. "$(dirname "$0")/../../env.sh"
export PATH=$CLANG_DIR:$PATH
O=$RT
CF="-target ${EMU_ARCH}-apple-${EMU_OS}${EMU_RT_IOS:-$EMU_VER}${EMU_TSUF} -Wno-incompatible-sysroot -isysroot $SDK -O2 -g0 -Wall -fno-common -funwind-tables -femit-dwarf-unwind=dwarf-only"
clang $CF -w -ffreestanding -fno-builtin -c "$B/src/macho-runtime/cxx/cxx-libc64.c" -o "$O/obj/cxx-libc64.o"
llvm-ar rcs "$O/libc.a" "$O/obj/cxx-libc64.o"
export SDKROOT=$SDK
"$LD" -arch arm64 -static -e start_dyn $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" \
  -pagezero_size 0 -image_base 0x200000000 "$O/dyld-start.o" -force_load "$O/libc.a" "$O/libhelpers.a" \
  -o "$O/libsystem" 2>&1 | grep -v "directory not found for option '-F" || true
