/* The callee of a structure passed by reference on armv7k relies on the
   alignment of its type.  A temporary of the caller has to have it, also when
   the mode of the structure needs less.  */
/* { dg-do run } */
/* { dg-options "-O0" } */

typedef float V __attribute__ ((vector_size (16)));
struct A { V v[2]; };
typedef union { int i; struct A a; } T;

__attribute__ ((noipa)) void
check (int x, T t)
{
  if ((__UINTPTR_TYPE__) &t % __alignof__ (T) || t.a.v[0][0] != 1
      || t.a.v[1][3] != 8 || x != 5)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
forward (T t, int x)
{
  check (x, t);
}

__attribute__ ((noipa)) void
call (int skip)
{
  volatile char pad[skip];
  pad[0] = 0;

  T t;
  t.a.v[0] = (V) { 1, 2, 3, 4 };
  t.a.v[1] = (V) { 5, 6, 7, 8 };
  forward (t, 5);
}

int
main (void)
{
  for (int i = 1; i <= 4; i++)
    call (8 * i);
  return 0;
}
