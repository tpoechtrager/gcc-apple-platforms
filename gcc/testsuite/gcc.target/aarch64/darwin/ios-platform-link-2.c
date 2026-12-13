/* Test that the link command of the iOS Simulator names its platform.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-simulator-version-min=14.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios-simulator 14.0 \[0-9\]+(\\.\[0-9\]+)*" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version macos|-macosx_version_min" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
