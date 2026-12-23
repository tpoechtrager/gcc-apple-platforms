// Test the offset of a base or member that is moved because an empty base of the
// same type is at its first offset.  Clang moves it by its reduced alignment.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof" }

struct Empty { };
struct A : Empty { int i; };
#pragma pack(push, 1)
struct B : Empty { A a; };
#pragma pack(pop)
static_assert (sizeof (B) == 5 && __builtin_offsetof (B, a) == 1, "B");
#pragma pack(push, 2)
struct E : Empty { A a; };
#pragma pack(pop)
static_assert (sizeof (E) == 6 && __builtin_offsetof (E, a) == 2, "E");
struct __attribute__ ((packed)) F : Empty { A a; };
static_assert (sizeof (F) == 5 && __builtin_offsetof (F, a) == 1, "F");
struct G : Empty { A a; };
static_assert (sizeof (G) == 8 && __builtin_offsetof (G, a) == 4, "G");
