# Sourced by build.sh when LIBCXX=1: build libc++ and libc++abi of llvm-project (the version of Clang) against the C
# library of the emulator, as /usr/lib/libc++abi.dylib and /usr/lib/libc++.1.dylib (which re-exports libc++abi, as
# on Apple platforms). It uses the variables and functions of build.sh: O, CF, LLVM_SRC, LU, par, wait_jobs,
# dylib_link, run, clang++.
step "libc++ and libc++abi (LIBCXX=1)"
LC=$LLVM_SRC/libcxx
LA=$LLVM_SRC/libcxxabi
CX=$O/libcxx
rm -rf "$CX"
mkdir -p "$CX/config" "$CX/obj" "$CX/aobj"
# What cmake would generate from libcxx/include/__config_site.in; the values are those of the SDK's libc++ (the
# libc++ of Xcode) but for the vendor availability annotations (not needed for the library itself).
cat >"$CX/config/__config_site" <<'SITE'
#ifndef _LIBCPP___CONFIG_SITE
#define _LIBCPP___CONFIG_SITE
#define _LIBCPP_ABI_VERSION 1
#define _LIBCPP_ABI_NAMESPACE __1
#define _LIBCPP_ABI_FORCE_ITANIUM 0
#define _LIBCPP_ABI_FORCE_MICROSOFT 0
#define _LIBCPP_HAS_THREADS 1
#define _LIBCPP_HAS_MONOTONIC_CLOCK 1
#define _LIBCPP_HAS_TERMINAL 1
#define _LIBCPP_HAS_MUSL_LIBC 0
#define _LIBCPP_HAS_THREAD_API_PTHREAD 1
#define _LIBCPP_HAS_THREAD_API_EXTERNAL 0
#define _LIBCPP_HAS_THREAD_API_WIN32 0
#define _LIBCPP_HAS_THREAD_API_C11 0
#define _LIBCPP_HAS_VENDOR_AVAILABILITY_ANNOTATIONS 0
#define _LIBCPP_HAS_FILESYSTEM 1
#define _LIBCPP_HAS_RANDOM_DEVICE 1
#define _LIBCPP_HAS_LOCALIZATION 1
#define _LIBCPP_HAS_UNICODE 1
#define _LIBCPP_HAS_WIDE_CHARACTERS 1
#define _LIBCPP_HAS_TIME_ZONE_DATABASE 0
#define _LIBCPP_INSTRUMENTED_WITH_ASAN 0
#define _LIBCPP_PSTL_BACKEND_SERIAL
#define _LIBCPP_LIBC_PICOLIBC 0
#define _LIBCPP_LIBC_NEWLIB 0
#define _LIBCPP_LIBC_LLVM_LIBC 0
#define _LIBCPP_HARDENING_MODE_DEFAULT _LIBCPP_HARDENING_MODE_NONE
#define _LIBCPP_ASSERTION_SEMANTIC_DEFAULT _LIBCPP_ASSERTION_SEMANTIC_IGNORE
#endif
SITE
cp "$LC/vendor/llvm/default_assertion_handler.in" "$CX/config/__assertion_handler"
# The SDKs of old deployment targets do not declare aligned_alloc, which the runtime's C library has (libc++ uses it
# for aligned operator new).
cat >"$CX/config/emu-compat.h" <<'COMPAT'
#ifdef __cplusplus
#include <stddef.h>
extern "C" void* aligned_alloc(size_t, size_t);
#endif
COMPAT
# -w: the warnings of libc++ itself are not ours to fix.
CXXF="$CF -w -std=c++26 -nostdinc++ -fexceptions -frtti -fvisibility=hidden -fvisibility-inlines-hidden -fsized-deallocation -faligned-allocation"
[ "$EMU_ARCH" = armv7k ] && CXXF="$CXXF -femit-dwarf-unwind=dwarf-only" # libunwind of armv7k has no compact unwind
CXXF="$CXXF -include $CX/config/emu-compat.h -isystem $CX/config -isystem $LC/include -I$LA/include -I$LU/include -I$LC/src -I$LA/src -I$LLVM_SRC/libc -DLIBC_NAMESPACE=__llvm_libc_common_utils"
# The iOS 4.2 SDK of armv6 is too old for the C headers of libc++ (clock_gettime, openat, O_CLOEXEC). The headers of a newer
# SDK serve; the functions that the 4.2 libSystem stub lacks are looked up by name when the dylib is loaded (flat namespace): the runtime's own
# libSystem has them.
if [ "$EMU_ARCH" = armv6 ]; then
  HSDK=$(python3 "$B/src/macho-runtime/tools/find-sdk.py" "$EMU_SDK_DIR" iPhoneOS armv7) || {
    echo "build.sh: libc++ for armv6 needs an iPhoneOS SDK with armv7 for its C headers" >&2
    exit 1
  }
  CXXF="$CXXF -isysroot ${HSDK%%$'\t'*}"
  export DYLIB_LD_EXTRA="-undefined suppress -flat_namespace"
fi
CXXF="$CXXF -D_LIBCPP_BUILDING_LIBRARY -D_LIBCPP_REMOVE_TRANSITIVE_INCLUDES -D_LIBCPP_HAS_THREAD_API_PTHREAD=1"
# libc++: every file of libcxx/src that applies to Apple platforms. new.cpp is in libc++abi (stdlib_new_delete.cpp).
cxx_sources="$(cd "$LC/src" && ls *.cpp filesystem/*.cpp ryu/*.cpp | grep -v '^new\.cpp$')"
for f in $cxx_sources; do
  o=$CX/obj/$(echo "${f%.cpp}" | tr / _).o
  par clang++ $CXXF -DLIBCXX_BUILDING_LIBCXXABI -c "$LC/src/$f" -o "$o"
done
# libc++abi: no cxa_thread_atexit.cpp on Apple platforms, and the exceptions are enabled.
abi_sources="cxa_aux_runtime cxa_default_handlers cxa_demangle cxa_exception_storage cxa_guard cxa_handlers cxa_vector
cxa_virtual stdlib_exception stdlib_stdexcept stdlib_typeinfo abort_message fallback_malloc private_typeinfo
stdlib_new_delete cxa_exception cxa_personality"
for f in $abi_sources; do
  par clang++ $CXXF -D_LIBCXXABI_BUILDING_LIBRARY -c "$LA/src/$f.cpp" -o "$CX/aobj/$f.o"
done
par clang $CF -w -fvisibility=hidden -c "$B/src/macho-runtime/libcxx/aligned-alloc.c" -o "$CX/aobj/aligned-alloc.o"
wait_jobs
# libhelpers.a: the compiler helpers (__umodsi3, __divdi3, ...) that 32-bit code calls and libSystem of the emulator lacks.
dylib_link libc++abi.dylib "$CX"/aobj/*.o "$O/libhelpers.a"
dylib_link libc++.1.dylib "$CX"/obj/*.o "$O/libhelpers.a" -reexport_library "$O/libc++abi.dylib"
