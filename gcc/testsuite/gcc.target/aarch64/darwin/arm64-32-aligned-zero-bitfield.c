/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-std=gnu11" } */

struct aligned_zero
{
  char head;
  unsigned long long : 0 __attribute__ ((aligned (4)));
  char tail;
};

_Static_assert (sizeof (struct aligned_zero) == 16, "record size");
_Static_assert (_Alignof (struct aligned_zero) == 8, "record alignment");
_Static_assert (__builtin_offsetof (struct aligned_zero, tail) == 8,
		"tail offset");
