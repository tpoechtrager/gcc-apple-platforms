/* Test that the atomic types of 8 bytes have the size, alignment and offsets
   that Clang gives them on ARM Darwin: 8 bytes alignment, because ldrexd and
   strexd need it, although a plain long long has 4 (8 on armv7k).  */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

struct S1 { char c; _Atomic long long x; };
struct S2 { char c; _Atomic double x; };
struct S3 { char c; _Atomic unsigned long long x; };
struct S4 { char c; long long x; };
struct S5 { char c; _Atomic int x; };

_Static_assert (_Alignof (_Atomic long long) == 8, "_Atomic long long");
_Static_assert (sizeof (_Atomic long long) == 8, "size of _Atomic long long");
_Static_assert (_Alignof (_Atomic double) == 8, "_Atomic double");
_Static_assert (sizeof (_Atomic double) == 8, "size of _Atomic double");
_Static_assert (_Alignof (_Atomic unsigned long long) == 8,
		"_Atomic unsigned long long");
_Static_assert (_Alignof (struct S1) == 8, "S1");
_Static_assert (sizeof (struct S1) == 16, "size of S1");
_Static_assert (__builtin_offsetof (struct S1, x) == 8, "offset in S1");
_Static_assert (_Alignof (struct S2) == 8, "S2");
_Static_assert (sizeof (struct S2) == 16, "size of S2");
_Static_assert (__builtin_offsetof (struct S2, x) == 8, "offset in S2");
_Static_assert (_Alignof (struct S3) == 8, "S3");
_Static_assert (sizeof (struct S3) == 16, "size of S3");
_Static_assert (__builtin_offsetof (struct S3, x) == 8, "offset in S3");
_Static_assert (_Alignof (struct S5) == 4, "S5");
_Static_assert (sizeof (struct S5) == 8, "size of S5");
_Static_assert (__builtin_offsetof (struct S5, x) == 4, "offset in S5");
#ifdef __ARM_ARCH_7K__
_Static_assert (_Alignof (long long) == 8, "long long");
_Static_assert (sizeof (struct S4) == 16, "size of S4");
_Static_assert (__builtin_offsetof (struct S4, x) == 8, "offset in S4");
#else
_Static_assert (_Alignof (long long) == 4, "long long");
_Static_assert (sizeof (struct S4) == 12, "size of S4");
_Static_assert (__builtin_offsetof (struct S4, x) == 4, "offset in S4");
#endif

/* Clang aligns the variables of the types of 8 bytes to 8, so that the
   atomic operations on them do not trap.  */
long long gl;
double gd;
int use (void) { return (int) gl + (int) gd; }

/* { dg-final { scan-assembler "\\.(zerofill|comm|lcomm)\[^\n\]*_gl,8,3" } } */
/* { dg-final { scan-assembler "\\.(zerofill|comm|lcomm)\[^\n\]*_gd,8,3" } } */

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
