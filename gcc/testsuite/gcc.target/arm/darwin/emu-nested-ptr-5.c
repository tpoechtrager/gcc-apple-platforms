/* The same as emu-nested-ptr-1.c without optimization and with -fPIC.  */
/* { dg-do run } */
/* { dg-options "-O0 -fPIC" } */

extern void abort (void);

typedef int (*fn) (int, int, int, int, int);

int __attribute__ ((noinline))
call (fn f, int a)
{
  return f (a, a + 1, a + 2, a + 3, a + 4);
}

int __attribute__ ((noinline))
outer (int x, int y)
{
  int n = 0;
  int inner (int a, int b, int c, int d, int e)
  {
    n++;
    return x * a + y * b + c + d + e + n;
  }
  int r = call (inner, 1);
  /* Same trampoline twice, and the outer variable has changed.  */
  r += call (inner, 2);
  if (n != 2)
    abort ();
  return r;
}

int
main (void)
{
  /* 10*1+3*2+3+4+5+1 = 29, 10*2+3*3+4+5+6+2 = 46 */
  if (outer (10, 3) != 29 + 46)
    abort ();
  return 0;
}
