/* Test that macOS 10.7, the first version that has them, gets the
   thread-local variables.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -mmacosx-version-min=10.7" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {@TLVP} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
