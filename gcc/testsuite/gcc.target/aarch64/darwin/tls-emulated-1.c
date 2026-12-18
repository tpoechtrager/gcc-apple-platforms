/* Test that -femulated-tls gives the emutls code that Clang's -femulated-tls
   gives, also for a deployment target that has thread-local variables.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mios-version-min=15.0 -femulated-tls" } */

__thread int a = 5;
__thread int z;
extern __thread int ext;

int
f (void)
{
  return a + z + ext;
}

/* { dg-final { scan-assembler {adrp\tx0, ___emutls_v\.a@PAGE\n} } } */
/* { dg-final { scan-assembler {bl\t___emutls_get_address\n} } } */
/* { dg-final { scan-assembler {___emutls_v\.z:\n} } } */
/* { dg-final { scan-assembler {___emutls_t\.a:\n} } } */
/* { dg-final { scan-assembler-not {TLVP|__thread_vars|__tlv_bootstrap} } } */
