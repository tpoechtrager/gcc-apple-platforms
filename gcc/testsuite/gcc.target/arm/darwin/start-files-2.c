/* Test the start file for iOS 3.0.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=3.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-lcrt1.o .* -lSystem -lgcc_s.1 " "3.0" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
