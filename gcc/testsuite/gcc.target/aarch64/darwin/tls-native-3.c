/* Test that the call of a thread-local variable keeps all registers except
   x0, x16, x17 and the link register.  The values of the arguments stay in
   registers across the accesses, and nothing needs a callee-saved register,
   so there is no spill.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mios-version-min=15.0 -ffixed-x18" } */

extern __thread int t1, t2;

int
f (int a, int b, int c, int d, int e, int g, int h)
{
  t1 = a;
  t2 = b;
  return t1 + t2 + c + d + e + g + h;
}

double
fp (double x, double y)
{
  t1 = 1;
  return x + y;
}

/* { dg-final { scan-assembler-not {x19} } } */
/* { dg-final { scan-assembler-not {\td[89],} } } */
/* { dg-final { scan-assembler-not {\[sp, [0-9]+\]} } } */
