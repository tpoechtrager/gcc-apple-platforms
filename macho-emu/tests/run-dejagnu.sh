#!/usr/bin/env bash
# run-dejagnu.sh [-o <outdir>] <runtest args...>: run GCC's testsuite with the board
# macho-emu without a make check. Needs a site.exp, which this script writes into
# <outdir>. TESTSUITE_DIR replaces the testsuite directory of G (the emulator has a copy of
# struct-layout-1.h). GCC_UNDER_TEST defaults to the shim (Clang). EXTRA_SITE_EXP is added
# to site.exp, for example set ALT_CC_UNDER_TEST ... and COMPAT_OPTIONS.
# Example: run-dejagnu.sh -o /tmp/dg execute.exp=2000*
. "$(dirname "$0")/../env.sh"
TRIPLET=$EMU_ARCH-apple-darwin10
[ "$EMU_ARCH" = arm64_32 ] && TRIPLET=arm64_32-apple-darwin27.3   # the triple of the GCC port, as for run-torture.py
OUT=$TMPDIR/dejagnu
if [ "$1" = -o ]; then OUT=$2; shift 2; fi
mkdir -p "$OUT"
export DEJAGNU=$OUT/site.exp
cat > "$OUT/site.exp" <<EOS
set rootme "$OUT"
set srcdir "${TESTSUITE_DIR:-$G/gcc/testsuite}"
set host_triplet x86_64-pc-linux-gnu
set build_triplet x86_64-pc-linux-gnu
set target_triplet $TRIPLET
set target_alias $TRIPLET
set CFLAGS ""
set CXXFLAGS ""
set HOSTCC "gcc"
set HOSTCXX "g++"
set HOSTCFLAGS "-g0"
set HOSTCXXFLAGS "-g0"
set TEST_ALWAYS_FLAGS ""
set TESTING_IN_BUILD_TREE 0
set HAVE_LIBSTDCXX_V3 0
set ENABLE_PLUGIN 0
set tmpdir "$OUT"
set GCC_UNDER_TEST "${GCC_UNDER_TEST:-$B/tests/gcc-shim}"
set GXX_UNDER_TEST "${GXX_UNDER_TEST:-$B/tests/gcc-shim}"
source "$B/tests/dejagnu/global.exp"
${EXTRA_SITE_EXP}
EOS
cd "$OUT" && runtest --tool "${TOOL:-gcc}" --srcdir "${TESTSUITE_DIR:-$G/gcc/testsuite}" --target_board macho-emu \
  --objdir "$OUT" --outdir "$OUT" "$@"
