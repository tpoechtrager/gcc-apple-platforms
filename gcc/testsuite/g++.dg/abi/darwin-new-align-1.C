// The alignment of operator new is 16 bytes on Darwin, as with Clang.
// { dg-do compile { target { *-*-darwin* && c++17 } } }

#include <new>
#include <cstddef>

static_assert (__STDCPP_DEFAULT_NEW_ALIGNMENT__ == 16, "");

#if defined (__x86_64__) || defined (__i386__)
static_assert (alignof (std::max_align_t) == 16, "");
#elif defined (__aarch64__) || defined (__ARM_ARCH_7K__)
static_assert (alignof (std::max_align_t) == 8, "");
#else
static_assert (alignof (std::max_align_t) == 4, "");
#endif

struct alignas (16) S { char c; };

S *f () { return new S; }
void g (S *p) { delete p; }

// { dg-final { scan-assembler-not "__Zn\[wa\]\[jm\]St11align_val_t" } }
// { dg-final { scan-assembler-not "__Zd\[la\]Pv\[jm\]?St11align_val_t" } }
