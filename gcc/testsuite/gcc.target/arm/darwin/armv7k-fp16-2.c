/* Test that the helper which truncates a double to half precision, which
   returns an integer in r0 in compiler-rt and libgcc, is called as such.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -O2" } */

__fp16
narrow (double d)
{
  return (__fp16) d;
}

/* { dg-final { scan-assembler "bl\t___truncdfhf2\n\tvmov\ts0, r0" } } */
