// Test that the tail padding of a base class is not reused if the class is POD
// by the rules of C++11, as in Clang for watchOS, but only then.
// { dg-do compile { target c++11 } }
// { dg-options "-arch armv7k -Wno-invalid-offsetof" }

struct A { int i; char c; };
struct B : A { char d; };
// Private members: POD by the rules of C++11, not by those of C++98.
class C { int i; char c; };
struct D : C { char d; };
// Not trivial: not POD.
struct E { int i; char c; E () {} };
struct F : E { char d; };

static_assert (__builtin_offsetof (B, d) == 8, "B");
static_assert (sizeof (D) == 12, "D");
static_assert (sizeof (F) == 8, "F");
static_assert (sizeof (B) == 12, "B");

int dummy;
