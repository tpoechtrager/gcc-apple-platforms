/* Test that -mtvos-simulator-version-min=8.0 has thread-local variables, as Clang does.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mtvos-simulator-version-min=8.0" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {_a@TLVPPAGE} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
