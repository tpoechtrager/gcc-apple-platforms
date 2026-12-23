// Test that the alignment of a virtual base does not change the alignment of the
// class as a base, as in Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

struct alignas (32) A { };
struct B : virtual A { alignas (16) double d; void *p; };
static_assert (sizeof (B) == 32 && alignof (B) == 32, "B");
struct C { virtual void f (); };
struct D : C, B { };
static_assert (__builtin_offsetof (D, d) == 32, "D");
