/* Test that x86_64 has no thread-local variables for the iOS Simulator below
   9.0, where ld64 rejects them.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -Wemulated-tls -mios-simulator-version-min=8.4" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need ios 9.0 or later" } */

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP} } } */
