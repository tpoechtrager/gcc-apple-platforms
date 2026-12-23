/* The operations on _Atomic structures whose size Darwin pads to a power of
   two.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-std=gnu11 -O2" } */
/* { dg-additional-options "-latomic" { target ia32 } } */

#include <stdatomic.h>

struct A { char c[3]; };
struct B { char c[5]; };

_Atomic struct A ga = { { 1, 2, 3 } };
_Atomic struct B gb;

__attribute__ ((noipa)) void
check (const char *p, int n, int first)
{
  for (int i = 0; i < n; i++)
    if (p[i] != first + i)
      __builtin_abort ();
}

__attribute__ ((noipa)) void
test_a (_Atomic struct A *p)
{
  /* The guard shows a copy of more than the three bytes.  */
  struct { struct A a; char guard; } r = { { { 0 } }, 42 };
  struct A x = { { 4, 5, 6 } }, y = { { 7, 8, 9 } }, z = x;

  r.a = *p;
  check (r.a.c, 3, 1);
  *p = x;
  r.a = atomic_load (p);
  check (r.a.c, 3, 4);
  r.a = atomic_exchange (p, y);
  check (r.a.c, 3, 4);
  if (atomic_compare_exchange_strong (p, &z, x))
    __builtin_abort ();
  check (z.c, 3, 7);
  if (!atomic_compare_exchange_strong (p, &z, x))
    __builtin_abort ();
  atomic_store (p, y);
  __atomic_load (p, &r.a, __ATOMIC_SEQ_CST);
  check (r.a.c, 3, 7);
  if (r.guard != 42)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
test_b (_Atomic struct B *p)
{
  struct B x = { { 1, 2, 3, 4, 5 } };
  atomic_init (p, x);
  struct { struct B b; char guard; } r = { { { 0 } }, 42 };
  r.b = atomic_load_explicit (p, memory_order_relaxed);
  check (r.b.c, 5, 1);
  if (r.guard != 42)
    __builtin_abort ();
}

int
main (void)
{
  _Static_assert (sizeof (ga) == 4 && sizeof (gb) == 8, "");
  test_a (&ga);
  test_b (&gb);

  struct A x = { { 1, 2, 3 } };
  _Atomic struct A la = x;
  struct A y = la;
  check (y.c, 3, 1);
  return 0;
}
