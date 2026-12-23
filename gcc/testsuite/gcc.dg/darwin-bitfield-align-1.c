/* Layout of bit-fields with an alignment attribute as Clang has it on
   Darwin.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=gnu11" } */

#define O(S, M) __builtin_offsetof (struct S, M)

typedef int aligned_int __attribute__ ((aligned (16)));
struct A { char c; aligned_int x : 5; char d; };

/* An alignment below that of the type does not move the bit-field to a
   unit of the type.  */
struct B { char c; long long x : 40 __attribute__ ((aligned (4))); char d; };
struct C { char c; long long x : 40 __attribute__ ((aligned (2))); char d; };

union G { aligned_int x : 5; char d; };
struct H { char c; aligned_int : 5; char d; };

_Static_assert (O (A, d) == 2, "");
_Static_assert (O (B, d) == 9, "");
_Static_assert (sizeof (struct C) == 8, "");
_Static_assert (O (C, d) == 7, "");
_Static_assert (sizeof (struct H) == 3, "");
_Static_assert (_Alignof (struct H) == 1, "");
_Static_assert (O (H, d) == 2, "");
#if defined (__x86_64__)
_Static_assert (sizeof (struct A) == 16, "");
_Static_assert (_Alignof (struct A) == 16, "");
_Static_assert (sizeof (struct B) == 16, "");
_Static_assert (_Alignof (struct B) == 8, "");
_Static_assert (_Alignof (struct C) == 8, "");
_Static_assert (sizeof (union G) == 16, "");
_Static_assert (_Alignof (union G) == 16, "");
#elif defined (__i386__)
_Static_assert (sizeof (struct A) == 16, "");
_Static_assert (_Alignof (struct A) == 16, "");
_Static_assert (sizeof (struct B) == 12, "");
_Static_assert (_Alignof (struct B) == 4, "");
_Static_assert (_Alignof (struct C) == 4, "");
_Static_assert (sizeof (union G) == 16, "");
_Static_assert (_Alignof (union G) == 16, "");
#elif defined (__aarch64__) && defined (__LP64__)
_Static_assert (sizeof (struct A) == 16, "");
_Static_assert (_Alignof (struct A) == 16, "");
_Static_assert (sizeof (struct B) == 16, "");
_Static_assert (_Alignof (struct B) == 8, "");
_Static_assert (_Alignof (struct C) == 8, "");
_Static_assert (sizeof (union G) == 16, "");
_Static_assert (_Alignof (union G) == 16, "");
#elif defined (__aarch64__)
_Static_assert (sizeof (struct A) == 3, "");
_Static_assert (_Alignof (struct A) == 1, "");
_Static_assert (sizeof (struct B) == 12, "");
_Static_assert (_Alignof (struct B) == 4, "");
_Static_assert (_Alignof (struct C) == 2, "");
_Static_assert (sizeof (union G) == 1, "");
_Static_assert (_Alignof (union G) == 1, "");
#elif defined (__ARM_ARCH_7K__)
_Static_assert (sizeof (struct A) == 3, "");
_Static_assert (_Alignof (struct A) == 1, "");
_Static_assert (sizeof (struct B) == 12, "");
_Static_assert (_Alignof (struct B) == 4, "");
_Static_assert (_Alignof (struct C) == 2, "");
_Static_assert (sizeof (union G) == 1, "");
_Static_assert (_Alignof (union G) == 1, "");
#elif defined (__arm__)
_Static_assert (sizeof (struct A) == 3, "");
_Static_assert (_Alignof (struct A) == 1, "");
_Static_assert (sizeof (struct B) == 12, "");
_Static_assert (_Alignof (struct B) == 4, "");
_Static_assert (_Alignof (struct C) == 2, "");
_Static_assert (sizeof (union G) == 1, "");
_Static_assert (_Alignof (union G) == 1, "");
#endif
