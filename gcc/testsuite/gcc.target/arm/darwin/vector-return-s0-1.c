/* armv7k returns a vector of one float in s0, as Clang does.  */
/* { dg-do compile { target { armv7k-*-darwin* } } } */
/* { dg-options "-O2" } */
/* { dg-final { scan-assembler {vldr(\.32)?\ts0, \[r0\]} } } */

typedef float v1sf __attribute__ ((vector_size (4)));

v1sf
f (v1sf *p)
{
  return *p;
}
