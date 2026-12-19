// Test that __alignof__ gives 8 for long long and double, as in Clang, also
// in templates and for enumerations, while alignof keeps 4.  libstdc++
// builds __aligned_buffer with __alignof__, so its node layouts are those
// that Clang gives with the libstdc++ headers.
// { dg-do compile { target { c++11 && { ! armv7k-*-darwin* } } } }

#include <ext/aligned_buffer.h>
#include <unordered_set>

enum class E : long long { a };
template <typename T> struct A { static const int v = __alignof__ (T); };
struct N { void *next; __gnu_cxx::__aligned_buffer<double> v; };

static_assert (__alignof__ (E) == 8, "");
static_assert (alignof (E) == 4, "");
static_assert (A<double>::v == 8, "");
static_assert (A<unsigned long long>::v == 8, "");
static_assert (alignof (long long) == 4, "");
static_assert (alignof (__gnu_cxx::__aligned_buffer<double>) == 8, "");
static_assert (alignof (__gnu_cxx::__aligned_buffer<long long>) == 8, "");
static_assert (sizeof (N) == 16 && __builtin_offsetof (N, v) == 8, "");
static_assert (sizeof (std::__detail::_Hash_node<double, false>) == 16, "");
