/* A zero-width bit-field has the alignment of its type, and at least that of
   32 bits, as with Clang on Darwin.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11" } */

#define O(S, M) __builtin_offsetof (struct S, M)

struct A { long long : 0; short d; };
struct B { char c; long long : 0; char d; };
typedef int int_8 __attribute__ ((aligned (8)));
struct C { char c; int_8 : 0; char d; };
struct D { char c; char : 0; char d; };
struct E { char c; int : 0; char d; };

_Static_assert (O (A, d) == 0, "");
_Static_assert (O (C, d) == 8, "");
_Static_assert (O (E, d) == 4, "");
#if defined (__x86_64__)
_Static_assert (sizeof (struct A) == 2, "");
_Static_assert (_Alignof (struct A) == 2, "");
_Static_assert (sizeof (struct B) == 9, "");
_Static_assert (_Alignof (struct B) == 1, "");
_Static_assert (O (B, d) == 8, "");
_Static_assert (sizeof (struct C) == 9, "");
_Static_assert (_Alignof (struct C) == 1, "");
_Static_assert (sizeof (struct D) == 2, "");
_Static_assert (_Alignof (struct D) == 1, "");
_Static_assert (O (D, d) == 1, "");
_Static_assert (sizeof (struct E) == 5, "");
_Static_assert (_Alignof (struct E) == 1, "");
#elif defined (__i386__)
_Static_assert (sizeof (struct A) == 2, "");
_Static_assert (_Alignof (struct A) == 2, "");
_Static_assert (sizeof (struct B) == 5, "");
_Static_assert (_Alignof (struct B) == 1, "");
_Static_assert (O (B, d) == 4, "");
_Static_assert (sizeof (struct C) == 9, "");
_Static_assert (_Alignof (struct C) == 1, "");
_Static_assert (sizeof (struct D) == 2, "");
_Static_assert (_Alignof (struct D) == 1, "");
_Static_assert (O (D, d) == 1, "");
_Static_assert (sizeof (struct E) == 5, "");
_Static_assert (_Alignof (struct E) == 1, "");
#elif defined (__aarch64__) && defined (__LP64__)
_Static_assert (sizeof (struct A) == 2, "");
_Static_assert (_Alignof (struct A) == 2, "");
_Static_assert (sizeof (struct B) == 9, "");
_Static_assert (_Alignof (struct B) == 1, "");
_Static_assert (O (B, d) == 8, "");
_Static_assert (sizeof (struct C) == 9, "");
_Static_assert (_Alignof (struct C) == 1, "");
_Static_assert (sizeof (struct D) == 2, "");
_Static_assert (_Alignof (struct D) == 1, "");
_Static_assert (O (D, d) == 1, "");
_Static_assert (sizeof (struct E) == 5, "");
_Static_assert (_Alignof (struct E) == 1, "");
#elif defined (__aarch64__)
_Static_assert (sizeof (struct A) == 8, "");
_Static_assert (_Alignof (struct A) == 8, "");
_Static_assert (sizeof (struct B) == 16, "");
_Static_assert (_Alignof (struct B) == 8, "");
_Static_assert (O (B, d) == 8, "");
_Static_assert (sizeof (struct C) == 16, "");
_Static_assert (_Alignof (struct C) == 8, "");
_Static_assert (sizeof (struct D) == 8, "");
_Static_assert (_Alignof (struct D) == 4, "");
_Static_assert (O (D, d) == 4, "");
_Static_assert (sizeof (struct E) == 8, "");
_Static_assert (_Alignof (struct E) == 4, "");
#elif defined (__ARM_ARCH_7K__)
_Static_assert (sizeof (struct A) == 8, "");
_Static_assert (_Alignof (struct A) == 8, "");
_Static_assert (sizeof (struct B) == 16, "");
_Static_assert (_Alignof (struct B) == 8, "");
_Static_assert (O (B, d) == 8, "");
_Static_assert (sizeof (struct C) == 16, "");
_Static_assert (_Alignof (struct C) == 8, "");
_Static_assert (sizeof (struct D) == 8, "");
_Static_assert (_Alignof (struct D) == 4, "");
_Static_assert (O (D, d) == 4, "");
_Static_assert (sizeof (struct E) == 8, "");
_Static_assert (_Alignof (struct E) == 4, "");
#elif defined (__arm__)
_Static_assert (sizeof (struct A) == 4, "");
_Static_assert (_Alignof (struct A) == 4, "");
_Static_assert (sizeof (struct B) == 8, "");
_Static_assert (_Alignof (struct B) == 4, "");
_Static_assert (O (B, d) == 4, "");
_Static_assert (sizeof (struct C) == 16, "");
_Static_assert (_Alignof (struct C) == 8, "");
_Static_assert (sizeof (struct D) == 8, "");
_Static_assert (_Alignof (struct D) == 4, "");
_Static_assert (O (D, d) == 4, "");
_Static_assert (sizeof (struct E) == 8, "");
_Static_assert (_Alignof (struct E) == 4, "");
#endif
