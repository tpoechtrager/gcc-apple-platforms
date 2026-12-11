/* Test that armv7k, like Clang, passes a _BitInt of more than 64 bits by
   reference and returns it in memory.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu23 -arch armv7k -O2" } */

typedef _BitInt (128) T;

T
inc (T x)
{
  return x + 1;
}

/* The argument is read through the address in r1.  */
/* { dg-final { scan-assembler "ldrd\t\[a-z0-9\]+, \[a-z0-9\]+, \\\[r1\\\]" } } */
/* { dg-final { scan-assembler "str\t\[a-z0-9\]+, \\\[sp" } } */
