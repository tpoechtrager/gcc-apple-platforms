/* Test that the call of a thread-local variable keeps r1 to r8, r10 and r11
   and the VFP registers, as the call of Clang does: values stay in registers
   over the accesses.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -march=armv7-a -mthumb -mios-version-min=9.0 -mfpu=neon -mfloat-abi=softfp" } */

__thread int a;
__thread int b;
extern double d (void);

double
f (double x, int i, int j, int k)
{
  int *pa = &a;
  int *pb = &b;
  return x * i + j * 2 + k + *pa + *pb;
}

/* The arguments in r0 to r3 and d0 are used after the two calls.  */
/* { dg-final { scan-assembler-not {push\t\{[^\}]*r[123]} } } */
/* { dg-final { scan-assembler-not {vstr|vpush} } } */
