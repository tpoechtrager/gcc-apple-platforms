// Test the size of a class with [[no_unique_address]] members and the offset of
// what follows them, as in Clang.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof -w" }

struct NonPod { NonPod (); long long l; char c; };

// The class is less aligned than its member, but still covers its tail padding.
#pragma pack(push, 1)
struct Tail { [[no_unique_address]] NonPod n; };
#pragma pack(pop)
static_assert (sizeof (Tail) == sizeof (NonPod), "Tail");

// The virtual base is at the end of V.  It does not count for the size of V::v
// in W, but its type cannot be placed again at the same address.
struct Empty { };
struct Empty2 : Empty { };
struct Empty3 : Empty { };
struct V : Empty3, virtual Empty2 { int i; char c; };
struct W { [[no_unique_address]] V v; char c; };
struct X { [[no_unique_address]] V v; Empty e[8]; };
const int ptr = sizeof (void *);
static_assert (sizeof (V) == ptr + 8, "V");
static_assert (__builtin_offsetof (W, c) == ptr + 5, "W");
static_assert (__builtin_offsetof (X, e) == ptr + 6, "X");

// The padding of the wide bit-field is part of the member.
struct Wide { Wide (); int i : 41; };
struct Y { [[no_unique_address]] Wide w; char c; };
static_assert (__builtin_offsetof (Y, c) == 6, "Y");
