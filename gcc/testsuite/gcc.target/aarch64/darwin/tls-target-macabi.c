/* Test that -mios-macabi-version-min=13.1 has thread-local variables, as Clang does.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mios-macabi-version-min=13.1" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {_a@TLVPPAGE} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
