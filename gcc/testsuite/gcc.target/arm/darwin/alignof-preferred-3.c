/* Test that __alignof__ is unchanged for armv7k, whose ABI aligns long long
   and double to 8, and that the layout uses the same alignment.  The values are those of Clang 23 for
   armv7k-apple-watchos.  */
/* { dg-do compile } */
/* { dg-options "-arch armv7k" } */

typedef long long ll4 __attribute__ ((aligned (4)));
struct s { long long l; };
struct t { int i; long long l; };

#define CHECK(N, E) typedef char check_##N[(E) ? 1 : -1]

CHECK (ll, __alignof__ (long long) == 8);
CHECK (d, __alignof__ (double) == 8);
CHECK (ld, __alignof__ (long double) == 8);
CHECK (ll4, __alignof__ (ll4) == 4);
CHECK (st, __alignof__ (struct s) == 8);
CHECK (all, _Alignof (long long) == 8);
CHECK (ad, _Alignof (double) == 8);
CHECK (off, __builtin_offsetof (struct t, l) == 8);
CHECK (sz, sizeof (struct t) == 16);
