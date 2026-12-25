/* Test the thread-local variables of Darwin for armv7k, which Clang has
   from watchOS 2 on, and emutls with a warning before.  */
/* { dg-do compile { target armv7k-*-darwin* } } */
/* { dg-options "-O2 -mwatchos-version-min=2.0" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {ldr\tip, \[r0\]\n\tblx\tip\n} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.long\t__tlv_bootstrap\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
