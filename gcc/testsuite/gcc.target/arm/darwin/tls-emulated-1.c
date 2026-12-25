/* Test that -femulated-tls gives emutls also for a deployment target that
   has thread-local variables, and no warning.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -mios-version-min=9.0 -femulated-tls -Wall" } */

__thread int a = 5;
extern __thread int ext;

int
f (void)
{
  return a + ext;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler {___emutls_v\.a:} } } */
/* { dg-final { scan-assembler-not {TLVP|__thread_vars|__tlv_bootstrap} } } */
