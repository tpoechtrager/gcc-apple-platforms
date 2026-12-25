/* A variadic homogeneous aggregate of armv7k starts in the next core register
   or stack slot that its elements allow, whatever the alignment of the
   aggregate, and va_arg reads it from there (Clang).  */
/* { dg-do run { target { armv7k-*-darwin* } } } */
/* { dg-options "-O2" } */

#include <stdarg.h>

struct __attribute__ ((aligned (16))) A4 { float x, y, z, w; };

__attribute__ ((noipa)) static void
check (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  for (int i = 1; i <= 4; i++)
    {
      union { int i; float f; } u;
      u.i = va_arg (ap, int);
      if (u.f != i)
	__builtin_abort ();
    }
  va_end (ap);
}

/* Read an aggregate that follows one int.  */

__attribute__ ((noipa)) static void
get (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  if (va_arg (ap, int) != 9)
    __builtin_abort ();
  struct A4 s = va_arg (ap, struct A4);
  if (s.x != 1 || s.y != 2 || s.z != 3 || s.w != 4)
    __builtin_abort ();
  va_end (ap);
}

static int
bits (float f)
{
  union { float f; int i; } u = { f };
  return u.i;
}

struct A4 s = { 1, 2, 3, 4 };

int
main (void)
{
  check (0, s);
  get (0, 9, bits (1), bits (2), bits (3), bits (4));
  return 0;
}
