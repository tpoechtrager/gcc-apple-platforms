/* Test that the warning of emulated thread-local storage has its own switch,
   and that -femulated-tls asks for the emulation without a warning.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=7.0 -Wno-emulated-tls" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {bl\t___emutls_get_address\n} } } */
