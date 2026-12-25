/* A union of long double and int is passed and returned like a structure of a
   long and a double, as Clang does on Darwin, also as a variadic argument.  */
/* { dg-do run { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2" } */

#include <stdarg.h>

typedef union { long double l; int i; } U;
struct P { long i; double d; };

/* The second eightbyte of the union, which is in an SSE register.  */
static double
high (const U *u)
{
  double d;
  __builtin_memcpy (&d, (const char *) u + 8, 8);
  return d;
}

__attribute__ ((noipa)) int
check (U u, double d)
{
  return u.i == 42 && high (&u) == d;
}

__attribute__ ((noipa)) U
make (void)
{
  U u;
  double d = 2.0;
  u.i = 42;
  __builtin_memcpy ((char *) &u + 8, &d, 8);
  return u;
}

__attribute__ ((noipa)) int
vcheck (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  U u = va_arg (ap, U);
  int k = va_arg (ap, int);
  va_end (ap);
  return u.i == 42 && high (&u) == 2.0 && k == 7;
}

int
main (void)
{
  struct P p = { 42, 2.0 };
  int (*volatile c) (struct P, double) = (int (*) (struct P, double)) check;
  struct P (*volatile m) (void) = (struct P (*) (void)) make;
  int (*volatile v) (int, ...) = vcheck;
  if (!c (p, 2.0))
    __builtin_abort ();
  struct P r = m ();
  /* The bytes of the union after the int are unspecified.  */
  if ((int) r.i != 42 || r.d != 2.0)
    __builtin_abort ();
  if (!v (1, p, 7))
    __builtin_abort ();
  return 0;
}
