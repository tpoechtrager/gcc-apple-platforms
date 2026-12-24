/* The alignment of members that are wider than 32 bits, as Clang has it on
   Darwin.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11 -Wno-psabi" } */

#define O(S, M) __builtin_offsetof (struct S, M)

struct A { _Atomic long long x; };
struct B { char c; struct A d; };
struct C { char c; _Atomic _Complex double d; };
struct D { char c; _Atomic _Complex long long d; };
struct E { char c; _Atomic double d; };

_Static_assert (sizeof (struct A) == 8, "");
_Static_assert (sizeof (struct B) == 16, "");
_Static_assert (sizeof (struct E) == 16, "");
_Static_assert (O (B, d) == 8, "");
_Static_assert (O (E, d) == 8, "");
_Static_assert (_Alignof (struct A) == 8, "");
#if defined (__x86_64__)
_Static_assert (sizeof (struct C) == 32, "");
_Static_assert (sizeof (struct D) == 32, "");
_Static_assert (O (C, d) == 16, "");
_Static_assert (O (D, d) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__i386__)
_Static_assert (sizeof (struct C) == 20, "");
_Static_assert (sizeof (struct D) == 20, "");
_Static_assert (O (C, d) == 4, "");
_Static_assert (O (D, d) == 4, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 4, "");
#elif defined (__aarch64__) && defined (__LP64__)
_Static_assert (sizeof (struct C) == 32, "");
_Static_assert (sizeof (struct D) == 32, "");
_Static_assert (O (C, d) == 16, "");
_Static_assert (O (D, d) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__aarch64__)
_Static_assert (sizeof (struct C) == 32, "");
_Static_assert (sizeof (struct D) == 32, "");
_Static_assert (O (C, d) == 16, "");
_Static_assert (O (D, d) == 16, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 16, "");
#elif defined (__ARM_ARCH_7K__)
_Static_assert (sizeof (struct C) == 24, "");
_Static_assert (sizeof (struct D) == 24, "");
_Static_assert (O (C, d) == 8, "");
_Static_assert (O (D, d) == 8, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 8, "");
#elif defined (__arm__)
_Static_assert (sizeof (struct C) == 20, "");
_Static_assert (sizeof (struct D) == 20, "");
_Static_assert (O (C, d) == 4, "");
_Static_assert (O (D, d) == 4, "");
_Static_assert (_Alignof (_Atomic _Complex double) == 4, "");
#endif
