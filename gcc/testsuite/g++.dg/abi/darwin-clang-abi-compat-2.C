// Test that the packed attribute of a class applies to its bases with
// -fclang-abi-compat=4, as in Clang 4.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4 -Wno-invalid-offsetof" }

struct Base { int i; };
struct __attribute__ ((packed)) Derived : Base { char c; };
static_assert (sizeof (Derived) == 5 && alignof (Derived) == 1, "Derived");

struct Char { char c; };
struct __attribute__ ((packed)) Two : Char, Base { char d; };
static_assert (sizeof (Two) == 6 && alignof (Two) == 1, "Two");
static_assert (__builtin_offsetof (Two, d) == 5, "Two::d");

struct __attribute__ ((packed)) Virtual : virtual Base { char c; };
struct __attribute__ ((packed)) Poly : Base { virtual void f (); };
struct Empty { };
struct __attribute__ ((packed)) OnlyBase : Base, Empty { };
static_assert (sizeof (OnlyBase) == 4 && alignof (OnlyBase) == 1, "OnlyBase");
