// Test the tail padding of a class with a [[no_unique_address]] member.  Such a
// member does not make the class a non-POD in Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

struct A { int a; short b; };
struct B { [[no_unique_address]] A a; char c; };
struct D : B { char d; };
static_assert (__builtin_offsetof (B, c) == 8 && sizeof (B) == 12, "B");
static_assert (__builtin_offsetof (D, d) == 12 && sizeof (D) == 16, "D");

struct Empty { };
struct E { [[no_unique_address]] Empty e; int i; char c; };
struct F : E { char d; };
static_assert (__builtin_offsetof (F, d) == 8 && sizeof (F) == 12, "F");
