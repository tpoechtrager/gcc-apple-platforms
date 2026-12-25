/* Test that -femulated-tls on a deployment target without thread-local
   variables is not diagnosed.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=7.0 -femulated-tls -Wall" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {bl\t___emutls_get_address\n} } } */
