// Test the alignment of a class with empty bases and empty [[no_unique_address]]
// members under #pragma pack, as in Clang.  The pragma does not apply to an empty
// base at offset zero.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

struct alignas (8) A { };
struct B { [[no_unique_address]] A a; char c; };
static_assert (sizeof (B) == 8 && alignof (B) == 8, "B");

struct E2 { int : 0; } __attribute__ ((aligned (4)));
struct Empty2 : E2 { };
#pragma pack(push, 2)
struct Base : Empty2 { char c; };
struct Member { [[no_unique_address]] Empty2 e; char c; };
// The second base cannot be placed at offset zero.
struct Second : E2 { };
struct AtEnd : Second { char c; [[no_unique_address]] E2 e; };
#pragma pack(pop)
static_assert (sizeof (Base) == 4 && alignof (Base) == 4, "Base");
static_assert (sizeof (Member) == 4 && alignof (Member) == 2, "Member");
static_assert (alignof (AtEnd) == 4, "AtEnd");

struct __attribute__ ((packed)) Packed { [[no_unique_address]] Empty2 e; char c; };
static_assert (sizeof (Packed) == 4 && alignof (Packed) == 1, "Packed");
