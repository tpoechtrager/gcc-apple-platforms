/* Test that a deployment target without thread-local variables gets emutls,
   with a warning at the first thread-local variable only.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wemulated-tls -mios-version-min=7.0" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need ios 8.0 or later" } */
__thread int z;

int
f (void)
{
  return a + z;
}

/* { dg-final { scan-assembler {bl\t___emutls_get_address\n} } } */
/* { dg-final { scan-assembler-not {TLVP|__thread_vars} } } */
