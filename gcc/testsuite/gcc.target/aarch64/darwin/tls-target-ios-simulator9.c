/* Test that -mios-simulator-version-min=9.0 has thread-local variables.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mios-simulator-version-min=9.0" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {_a@TLVPPAGE} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
