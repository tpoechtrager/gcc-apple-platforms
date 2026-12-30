/* Test that __alignof__ gives the alignment that Clang prefers for long
   long and double, 8, while _Alignof and the layout keep the alignment of
   the ABI, 4.  The values are those of Clang 23 for armv7-apple-ios.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-std=gnu11" } */

typedef long long ll4 __attribute__ ((aligned (4)));
typedef long long ll16 __attribute__ ((aligned (16)));
typedef double dbl_t;
enum big { BIG = 0x100000000LL };
struct s { long long l; };
struct t { int i; long long l; };

#define CHECK(N, E) typedef char check_##N[(E) ? 1 : -1]

CHECK (ll, __alignof__ (long long) == 8);
CHECK (ull, __alignof__ (unsigned long long) == 8);
CHECK (d, __alignof__ (double) == 8);
CHECK (cvd, __alignof__ (const volatile double) == 8);
CHECK (td, __alignof__ (dbl_t) == 8);
CHECK (arr, __alignof__ (double[3]) == 8);
CHECK (arr2, __alignof__ (long long[2][2]) == 8);
CHECK (cd, __alignof__ (_Complex double) == 8);
CHECK (en, __alignof__ (enum big) == 8);
/* No change for long double, for types with an alignment of their own,
   for records and for the other types.  */
CHECK (ld, __alignof__ (long double) == 4);
CHECK (ll4, __alignof__ (ll4) == 4);
CHECK (ll4a, __alignof__ (ll4[2]) == 4);
CHECK (ll16, __alignof__ (ll16) == 16);
CHECK (st, __alignof__ (struct s) == 4);
CHECK (f, __alignof__ (float) == 4);
CHECK (cf, __alignof__ (_Complex float) == 4);
/* _Alignof and the layout keep the alignment of the ABI.  */
CHECK (all, _Alignof (long long) == 4);
CHECK (ad, _Alignof (double) == 4);
CHECK (off, __builtin_offsetof (struct t, l) == 4);
CHECK (sz, sizeof (struct t) == 12);

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
