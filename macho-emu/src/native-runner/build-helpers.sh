#!/usr/bin/env bash
# Build the helpers of emu-run --native into build/native-runner/: helper32 (32-bit ARM Linux), helper64
# (aarch64) and helper-x86_64. Static, no libc. Needs Clang with these targets and ld.lld; run it on any host
# (override CC and LD if needed). The addresses must match AREA32 and AREA64 in src/loader/cpu/native/native.cpp.
set -e
D=$(cd "$(dirname "$0")" && pwd)
OUT=$D/../../build/native-runner
mkdir -p "$OUT"
CC=${CC:-clang}
LD=${LD:-ld.lld}
T=$(mktemp -d)
trap 'rm -rf "${T:?}"' EXIT
C="-static -nostdlib -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -O2"
build() { # name target base asm flags
  $CC -target "$2" $C $5 -c "$D/$4" -o "$T/s.o"
  $CC -target "$2" $C $5 -c "$D/helper.c" -o "$T/c.o"
  $LD --defsym BASE="$3" -T "$D/helper.ld" -z max-page-size=4096 -z norelro -o "$OUT/$1" "$T/s.o" "$T/c.o"
}
build helper32 armv7a-linux-gnueabihf 0xe0000000 helper-arm.S "-marm -mfpu=none -mfloat-abi=soft -fno-pic"
build helper64 aarch64-linux-gnu 0x4000000000 helper-aarch64.S "-mgeneral-regs-only"
build helper-x86_64 x86_64-linux-gnu 0x4000000000 helper-x86_64.S "-mno-sse -mno-red-zone -fpie"
