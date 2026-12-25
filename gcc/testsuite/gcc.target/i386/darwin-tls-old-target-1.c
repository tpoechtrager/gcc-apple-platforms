/* Test that macOS 10.6, which has no thread-local variables, gets emutls
   with a warning at the first thread-local variable only, and not with
   -femulated-tls.  Clang has the thread-local variables from 10.7 on.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -Wemulated-tls -mmacosx-version-min=10.6" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need macos 10.7 or later" } */
__thread int z;

int
f (void)
{
  return a + z;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP|__thread_vars|__tlv_bootstrap} } } */
