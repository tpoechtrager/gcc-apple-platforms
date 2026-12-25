/* Test that a deployment target without thread-local variables gets emutls,
   with a warning at the first thread-local variable only.  Clang has them
   from iOS 9 on 32-bit ARM.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -Wemulated-tls -mios-version-min=8.0" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need ios 9.0 or later" } */
__thread int z;

int
f (void)
{
  return a + z;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP|__thread_vars|__tlv_bootstrap} } } */
