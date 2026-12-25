// Test that std::atomic<double> and std::atomic_ref<double> have alignment 8,
// as in libc++: the 8-byte atomic operations of libSystem need an 8-byte
// aligned address, and double has alignment 4 on 32-bit ARM Darwin.
// { dg-do compile }
// { dg-options "-O2 -std=gnu++20 -arch armv7" }

#include <atomic>
#include <cstddef>

static_assert (alignof (std::atomic<double>) == 8, "");
static_assert (alignof (std::atomic<long double>) == 8, "");
static_assert (alignof (std::atomic<float>) == 4, "");
static_assert (std::atomic_ref<double>::required_alignment == 8, "");
static_assert (std::atomic_ref<float>::required_alignment == 4, "");

struct S
{
  char c;
  std::atomic<double> d;
};

static_assert (offsetof (S, d) == 8 && sizeof (S) == 16, "");

extern void use (void *);

// A local object must be aligned to 8 although the stack is aligned to 4.
void
f ()
{
  std::atomic<double> a (1.0);
  use (&a);
}

// { dg-final { scan-assembler "bic\[ \t\]+r\[0-9\]+, r\[0-9\]+, #7" } }
