/* Test that -miphonesimulator-version-min= gives the platform of the iOS
   Simulator to the linker.  */
/* { dg-do link } */
/* { dg-additional-options "-miphonesimulator-version-min=14.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios-simulator 14.0 " "link" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
