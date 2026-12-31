/* Test that x86_64 has thread-local variables for the iOS Simulator from
   9.0 on.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mios-simulator-version-min=9.0" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {_a@TLVP\(%rip\)} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
