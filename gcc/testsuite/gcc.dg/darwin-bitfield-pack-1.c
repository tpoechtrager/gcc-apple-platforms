/* An aligned bit-field under #pragma pack or in a packed structure is placed
   as Clang places it on Darwin.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11" } */

#define O(S, M) __builtin_offsetof (struct S, M)

/* An alignment above the pack value does not move the bit-field.  */
#pragma pack (push, 2)
struct A { char a; int b : 7 __attribute__ ((aligned (8))); int c : 13; char d; };
struct B { char a; int b : 7 __attribute__ ((aligned (4))); char d; };
/* One up to the pack value does.  */
struct C { char a; int b : 7 __attribute__ ((aligned (2))); char d; };
#pragma pack (pop)

#pragma pack (push, 4)
struct D { char a; int b : 7 __attribute__ ((aligned (8))); char d; };
struct E { char a; long long b : 7 __attribute__ ((aligned (4))); char d; };
#pragma pack (pop)

/* The attribute packed does not limit the alignment.  */
struct __attribute__ ((packed)) F
{ char a; int b : 7 __attribute__ ((aligned (8))); int c : 13; char d; };
struct G
{ char a; int b : 7 __attribute__ ((packed, aligned (4))); char d; };

/* The next bit-field starts behind one that the pragma does not move.  */
#pragma pack (push, 2)
struct H { int a : 31; unsigned short b : 16 __attribute__ ((aligned (16))); char d; };
#pragma pack (pop)

_Static_assert (sizeof (struct A) == 6, "");
_Static_assert (_Alignof (struct A) == 2, "");
_Static_assert (O (A, d) == 4, "");
_Static_assert (sizeof (struct B) == 4, "");
_Static_assert (_Alignof (struct B) == 2, "");
_Static_assert (O (B, d) == 2, "");
_Static_assert (sizeof (struct C) == 4, "");
_Static_assert (_Alignof (struct C) == 2, "");
_Static_assert (O (C, d) == 3, "");
_Static_assert (sizeof (struct D) == 4, "");
_Static_assert (_Alignof (struct D) == 4, "");
_Static_assert (O (D, d) == 2, "");
_Static_assert (sizeof (struct E) == 8, "");
_Static_assert (_Alignof (struct E) == 4, "");
_Static_assert (O (E, d) == 5, "");
_Static_assert (sizeof (struct F) == 16, "");
_Static_assert (_Alignof (struct F) == 8, "");
_Static_assert (O (F, d) == 11, "");
_Static_assert (sizeof (struct G) == 8, "");
_Static_assert (_Alignof (struct G) == 4, "");
_Static_assert (O (G, d) == 5, "");
_Static_assert (sizeof (struct H) == 8, "");
_Static_assert (_Alignof (struct H) == 2, "");
_Static_assert (O (H, d) == 6, "");
