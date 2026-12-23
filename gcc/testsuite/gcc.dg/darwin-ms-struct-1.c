/* #pragma ms_struct and the ms_struct attribute lay out structures as Clang
   does on Darwin, on every architecture.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11" } */

#define O(S, M) __builtin_offsetof (struct S, M)

#pragma ms_struct on
struct A { char c : 3; int i : 4; };
struct B { char c; long long x; char d; };
struct C { float f; signed char : 1; short s; int b : 24; unsigned m : 17; char d; };
union U { long long x : 3; };
struct D { signed char a : 1; unsigned b : 32; signed char c : 8; short d : 16; char e; };
struct E { char c; int : 0; char d; };
struct F { int a : 3; int : 0; char d; };
#pragma ms_struct off
typedef int aligned_int __attribute__ ((aligned (16)));
struct __attribute__ ((ms_struct)) G { aligned_int a : 17; char b : 8; short c; unsigned d : 9; char e; };
#pragma pack (push, 2)
struct __attribute__ ((ms_struct)) H { char c; long long x; int a : 3; char d; };
#pragma pack (pop)

_Static_assert (sizeof (struct A) == 8, "");
_Static_assert (_Alignof (struct A) == 4, "");
_Static_assert (sizeof (struct B) == 24, "");
_Static_assert (_Alignof (struct B) == 8, "");
_Static_assert (O (B, d) == 16, "");
_Static_assert (sizeof (struct C) == 20, "");
_Static_assert (_Alignof (struct C) == 4, "");
_Static_assert (O (C, d) == 16, "");
_Static_assert (sizeof (union U) == 8, "");
_Static_assert (_Alignof (union U) == 1, "");
_Static_assert (sizeof (struct D) == 16, "");
_Static_assert (_Alignof (struct D) == 4, "");
_Static_assert (O (D, e) == 12, "");
_Static_assert (sizeof (struct E) == 2, "");
_Static_assert (_Alignof (struct E) == 1, "");
_Static_assert (O (E, d) == 1, "");
_Static_assert (sizeof (struct F) == 8, "");
_Static_assert (_Alignof (struct F) == 4, "");
_Static_assert (O (F, d) == 4, "");
_Static_assert (sizeof (struct G) == 16, "");
_Static_assert (_Alignof (struct G) == 4, "");
_Static_assert (O (G, e) == 12, "");
_Static_assert (sizeof (struct H) == 16, "");
_Static_assert (_Alignof (struct H) == 2, "");
_Static_assert (O (H, d) == 14, "");
