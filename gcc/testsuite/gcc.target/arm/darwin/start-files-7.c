/* Test the start file of a bundle for iOS 3.0.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=3.0 -bundle -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-lbundle1.o " "bundle" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
