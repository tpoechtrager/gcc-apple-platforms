/* Test that -femulated-tls gives emutls for arm64_32.  */
/* { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } } */
/* { dg-options "-mabi=ilp32 -O2 -mwatchos-version-min=9.0 -femulated-tls" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
/* { dg-final { scan-assembler-not {TLVP} } } */
