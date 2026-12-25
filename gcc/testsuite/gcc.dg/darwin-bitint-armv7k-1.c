/* armv7k passes a _BitInt of more than 64 bits by value, in r0 to r3 and on
   the stack, and returns it in memory, also in a sibling call.  */
/* { dg-do run { target { armv7k*-*-darwin* } } } */
/* { dg-options "-std=gnu23" } */

typedef _BitInt (128) T;
struct S { int w[4]; };

__attribute__ ((noipa)) T
get (T x)
{
  return x;
}

/* The first argument of get2 starts in r2, the second one is on the stack.  */
__attribute__ ((noipa)) T
get2 (int i, T x, T y)
{
  return i ? x : y;
}

__attribute__ ((noipa)) T
tail (int i, T x, T y)
{
  return get2 (!i, y, x);
}

int
main (void)
{
  union { T t; struct S s; } a, b, r;
  a.s = (struct S) { { 0x01020304, 0x11121314, 0x21222324, 0x31323334 } };
  b.s = (struct S) { { 0x41424344, 0x51525354, 0x61626364, 0x71727374 } };

  /* Call get2 as a function with integer arguments: i is in r1 after the
     address of the result, x starts in r2 and the rest is on the stack.  */
  T (*volatile g) (int, long long, long long, long long, long long)
    = (T (*) (int, long long, long long, long long, long long)) (void *) get2;
  union { struct S s; long long l[2]; } al = { a.s }, bl = { b.s };
  r.t = g (1, al.l[0], al.l[1], bl.l[0], bl.l[1]);
  if (__builtin_memcmp (&r, &a, sizeof (T)))
    __builtin_abort ();
  r.t = g (0, al.l[0], al.l[1], bl.l[0], bl.l[1]);
  if (__builtin_memcmp (&r, &b, sizeof (T)))
    __builtin_abort ();

  r.t = tail (1, a.t, b.t);
  if (r.t != a.t)
    __builtin_abort ();
  r.t = get (b.t);
  if (r.t != b.t)
    __builtin_abort ();
  return 0;
}
