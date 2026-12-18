/* Test that -femulated-tls on macOS 10.6 and on later versions gives emutls
   without a warning, and 10.7 gets the thread-local variables.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -mmacosx-version-min=10.6 -femulated-tls -Wall" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP|__tlv_bootstrap} } } */
