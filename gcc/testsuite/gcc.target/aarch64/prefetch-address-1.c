/* GAS takes every address of a DImode load in prfm.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

static char a[64] __attribute__ ((aligned (8)));

void
f (char *p, long i)
{
  __builtin_prefetch (p + i, 1, 3);
}

void
g (void)
{
  __builtin_prefetch (a, 0, 3);
}

/* { dg-final { scan-assembler {prfm\tPSTL1KEEP, \[x0, x1\]} { target { ! *-*-darwin* } } } } */
/* { dg-final { scan-assembler {prfm\tPLDL1KEEP, \[x[0-9]+, #:lo12:} { target { { ! *-*-darwin* } && { ! ilp32 } } } } } */
