/* A named argument of a variadic function that is split between registers
   and the stack, or starts in the register save area, is only as aligned as
   that place, not necessarily as its type.  */
/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi" } */

#include <stdarg.h>

typedef long long V __attribute__ ((vector_size (16)));
struct S { V v; };

static void
check (const void *p, long long base)
{
  V c;
  __builtin_memcpy (&c, p, sizeof c);
  if (c[0] != base || c[1] != base + 1)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
f (int a, struct S s, ...)
{
  va_list ap;
  va_start (ap, s);
  if (a != 1 || va_arg (ap, int) != 77)
    __builtin_abort ();
  va_end (ap);
  V c = s.v;
  check (&c, 10);
}

__attribute__ ((noipa)) void
g (int a, int b, int c, V v, ...)
{
  va_list ap;
  va_start (ap, v);
  if (a != 1 || b != 2 || c != 3 || va_arg (ap, int) != 77)
    __builtin_abort ();
  va_end (ap);
  V d = v;
  check (&d, 20);
}

__attribute__ ((noipa)) void
h (V *p)
{
  check (p, 30);
}

__attribute__ ((noipa)) void
i (int a, struct S s, ...)
{
  V *p = &s.v;
  __UINTPTR_TYPE__ addr;
  __asm__ ("" : "=r" (addr) : "0" (p));
  if (addr & (__alignof__ (V) - 1))
    __builtin_abort ();
  h (p);
}

int
main (void)
{
  struct S s = { { 10, 11 } };
  struct S t = { { 30, 31 } };
  V v = { 20, 21 };
  f (1, s, 77);
  g (1, 2, 3, v, 77);
  i (1, t);
  return 0;
}
