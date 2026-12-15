#!/usr/bin/env bash
# run-dejagnu-cxx.sh -o <outdir> <runtest args...>: the C++ testsuite with the GCC of the build
# tree, libsupc++ (LIBSTDCXX=1: libstdc++) and libgcc, linked statically, run in the emulator. MODE
# (default -marm) and OPTS are added to the compiler. ALT=1: Clang as the alternate
# compiler for g++.dg/compat, with the option lists of COMPAT_OPTS.
D=$(cd "$(dirname "$0")" && pwd)
. "$D/abi-env.sh"
L=$GBT; S=$L/libstdc++-v3
INC="-nostdinc++ -I$S/include/$(basename "$GBT") -I$S/include -I$G/libstdc++-v3/libsupc++"
export TOOL=g++
export GXX_UNDER_TEST="$GB/xg++ -B$GB/ ${MODE--marm} $INC $OPTS"
lib=$S/libsupc++/.libs/libsupc++.a
[ -n "$LIBSTDCXX" ] && lib="$S/src/.libs/libstdc++.a"
export EMU_HELPERS="$lib $L/libgcc/libgcc.a $L/libgcc/${EHLIB:-libemutls_w.a}"
if [ -n "$ALT" ]; then
  [ -n "$COMPAT_OPTS" ] || COMPAT_OPTS='[list {-marm -O0 -static} {-marm -O0}] [list {-marm -O2 -static} {-marm -O2}]'
  export EXTRA_SITE_EXP="set ALT_CXX_UNDER_TEST \"$D/gcc-shim $INC\"
set COMPAT_OPTIONS [list $COMPAT_OPTS]"
fi
exec "$D/run-dejagnu.sh" "$@"
