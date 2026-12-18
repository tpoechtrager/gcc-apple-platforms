/* Test that -mios-simulator-version-min=7.0 gets emulated thread-local storage, as Clang rejects the thread-local variables there.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wemulated-tls -mios-simulator-version-min=7.0" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage" } */

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP} } } */
