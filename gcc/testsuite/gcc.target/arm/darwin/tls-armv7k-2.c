/* Test that armv7k gets emutls with a warning before watchOS 2.  */
/* { dg-do compile { target armv7k-*-darwin* } } */
/* { dg-options "-O2 -Wemulated-tls -mwatchos-version-min=1.0" } */

__thread int a = 5; /* { dg-warning "using emulated thread-local storage, as thread-local variables need watchos 2.0 or later" } */

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {___emutls_get_address} } } */
