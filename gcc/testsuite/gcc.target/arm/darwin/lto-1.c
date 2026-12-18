/* Test that -flto links: lto1 registers the MVE types of the target, whose
   alignment assert does not hold for the APCS of Darwin, which has no MVE.  */
/* { dg-do link } */
/* { dg-options "-O2 -flto -nodefaultlibs -lSystem" } */

int
main (void)
{
  return 0;
}
