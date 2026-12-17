/* Test that vector arguments on the stack and spilled vectors are not
   loaded or stored with an alignment hint: the stack is aligned to a word.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -arch armv7" } */

typedef int v4si __attribute__ ((vector_size (16)));
typedef short v4hi __attribute__ ((vector_size (8)));

v4si f (int a, int b, int c, int d, v4si x, v4si y)
{
  return x + y;
}

v4hi h (int a, int b, int c, int d, v4hi x, v4hi y)
{
  return x + y;
}

extern v4si g (v4si, v4si, v4si, v4si, v4si, v4si);

v4si k (v4si a, v4si b, v4si c, v4si d)
{
  return g (a, b, c, d, a + b, c * d) + a;
}

/* { dg-final { scan-assembler-not "\\\[sp\[^\]\]*:" } } */
/* { dg-final { scan-assembler "vld1\\.(32|64)\t\{\[^\}\]*\}, \\\[sp\\\]" } } */
