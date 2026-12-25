/* Test that armv7k passes a vector of 32 or 64 bytes in VFP registers, as
   Clang does, and returns it in memory.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -O2" } */

typedef char v32 __attribute__ ((vector_size (32)));
typedef char v64 __attribute__ ((vector_size (64)));

int
use32 (v32 a, int b)
{
  return a[3] + b;
}

int
use64 (v64 a, int b)
{
  return a[63] + b;
}

extern v32 ret32 (void);

int
get (void)
{
  v32 r = ret32 ();
  return r[1];
}

/* The vector of 32 bytes is in d0 to d3, the byte 3 in s0, and the byte 63 of
   the one of 64 bytes is in s15.  */
/* { dg-final { scan-assembler "vmov\tr3, s0\t@ int" } } */
/* { dg-final { scan-assembler "vmov\tr3, s15\t@ int" } } */
/* The result is returned through the address in r0, aligned to 32 bytes.  */
/* { dg-final { scan-assembler "bic\tr0, r0, #31\n(\[^\n\]*\n)?\tbl\t_ret32" } } */
