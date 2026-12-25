/* Test that LDRD and STRD in ARM mode name both registers, as the assembler of
   LLVM wants it.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -marm -O2" } */

long long
load (long long *p)
{
  return *p;
}

void
store (long long *p, long long v)
{
  p[1] = v;
}

/* { dg-final { scan-assembler "ldrd\tr0, r1, \\\[r0\\\]" } } */
/* { dg-final { scan-assembler "strd\tr2, r3, \\\[r0, #8\\\]" } } */
