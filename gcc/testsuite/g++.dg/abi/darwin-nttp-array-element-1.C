// The decayed array and the address of its first element are the same
// template argument.
// { dg-do compile { target { *-*-darwin* && c++20 } } }

extern int array[4];
extern int grid[2][3];
struct S { int m[2]; };
extern S s;
constexpr int *first = &array[0];

template <auto V> struct T { };
template <const int *P> struct C { };

static_assert (__is_same (T<&array[0]>, T<array>));
static_assert (__is_same (T<first>, T<array>));
static_assert (__is_same (T<&grid[0]>, T<grid>));
static_assert (__is_same (T<&grid[1][0]>, T<grid[1]>));
static_assert (__is_same (T<&s.m[0]>, T<s.m>));
static_assert (__is_same (C<&array[0]>, C<array>));
static_assert (!__is_same (T<&array[1]>, T<array>));
static_assert (!__is_same (T<&array>, T<&array[0]>));

void f1 (T<&array[0]> *) { }
void f2 (C<&grid[1][0]> *) { }

// { dg-final { scan-assembler "__Z2f1P1TIXadsoiL_Z5arrayEEEE:" } }
// { dg-final { scan-assembler "__Z2f2P1CIXadsoKiL_Z4gridE12EEE:" } }

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
