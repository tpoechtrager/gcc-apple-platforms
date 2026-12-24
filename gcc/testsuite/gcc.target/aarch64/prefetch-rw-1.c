/* The second argument of __builtin_prefetch can be 2, which selects a
   read, also in the unscaled form that Darwin uses.  With ILP32, the address
   is computed first.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2" } */

void
f (char *p)
{
  __builtin_prefetch (p - 8, 2, 3);
}

/* { dg-final { scan-assembler {prfu?m\tPLDL1KEEP, \[x[0-9]+, -8\]} } } */
