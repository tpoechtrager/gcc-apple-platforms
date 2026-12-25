/* Test the iOS Simulator: x86_64 has the thread-local variables from 8.0
   on, i386 from 10.0 on.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -Wemulated-tls -mios-simulator-version-min=7.0" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need ios 1?\[08\].0 or later" } */

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
