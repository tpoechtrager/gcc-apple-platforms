// Test that the C++ ABI definitions of ARM Darwin are the ones of the ARM C++
// ABI, as in Clang: a 32-bit guard variable whose lowest bit says that the
// initialization is done, array cookies with the element size, and
// constructors and destructors that return this.
// { dg-do compile { target arm*-*-darwin* } }

#include <cxxabi.h>

static_assert (sizeof (__cxxabiv1::__guard) == 4, "32-bit guard variable");
static_assert (_GLIBCXX_GUARD_BIT == 1, "lowest bit of the guard variable");
static_assert (_GLIBCXX_ELTSIZE_IN_COOKIE == 1, "element size in the cookie");
static_assert (__is_same (__cxxabiv1::__cxa_cdtor_return_type, void *),
	       "constructors and destructors return this");
static_assert (__is_same (__cxxabiv1::__cxa_vec_ctor_return_type, void *),
	       "__cxa_vec_ctor returns the array");
