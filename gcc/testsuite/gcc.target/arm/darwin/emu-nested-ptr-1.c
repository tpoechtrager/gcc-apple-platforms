/* Test pointers to nested functions that use variables of the outer
   function: the trampolines are entries of a table in libgcc, no code is made
   at run time.  The arguments in r0-r3 and on the stack, the result and the
   static chain have to arrive.  */
/* { dg-do run } */
/* { dg-options "-O1 -marm" } */
/* ld64 makes a veneer for a call from ARM code to a weak function in Thumb
   code (libgcc is Thumb for armv7) and warns that it cannot be overridden.  */
/* { dg-prune-output "direct access in function .* to global weak symbol" } */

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
