/* Test that armv7k, like Clang, passes a _BitInt of more than 64 bits by
   value and returns it in memory.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu23 -arch armv7k -O2" } */

typedef _BitInt (128) T;

T
inc (T x)
{
  return x + 1;
}

/* The result goes to the address in r0 and the argument starts in r2 and r3,
   so nothing is read through an address in r1.  */
/* { dg-final { scan-assembler-not "\\\[r1" } } */
/* { dg-final { scan-assembler "\\\[r0" } } */
