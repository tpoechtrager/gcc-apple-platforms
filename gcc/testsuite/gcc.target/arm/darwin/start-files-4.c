/* Test that programs for iOS 6.0 have no start file.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=6.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "crt1|-lgcc_s" "6.0" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
