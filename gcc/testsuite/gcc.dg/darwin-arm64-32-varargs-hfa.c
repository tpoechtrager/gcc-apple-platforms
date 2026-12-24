/* { dg-do run { target { arm64_32-*-darwin* aarch64_32-*-darwin* } } } */
/* { dg-options "-O2" } */

#include <stdarg.h>

struct __attribute__((aligned (32))) doubles { double a, b, c, d; };
struct floats { float a __attribute__((aligned (16))); float b, c, d; };

__attribute__((noipa)) static void
check (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  if (va_arg (ap, double) != 1.0)
    __builtin_abort ();
  struct doubles d = va_arg (ap, struct doubles);
  if (d.a != 2.0 || d.b != 3.0 || d.c != 4.0 || d.d != 5.0)
    __builtin_abort ();
  if (va_arg (ap, int) != 6)
    __builtin_abort ();
  struct floats f = va_arg (ap, struct floats);
  if (f.a != 7.0f || f.b != 8.0f || f.c != 9.0f || f.d != 10.0f)
    __builtin_abort ();
  if (va_arg (ap, int) != 11)
    __builtin_abort ();
  va_end (ap);
}

int
main (void)
{
  struct doubles d = { 2.0, 3.0, 4.0, 5.0 };
  struct floats f = { 7.0f, 8.0f, 9.0f, 10.0f };
  check (0, 1.0, d, 6, f, 11);
  return 0;
}
