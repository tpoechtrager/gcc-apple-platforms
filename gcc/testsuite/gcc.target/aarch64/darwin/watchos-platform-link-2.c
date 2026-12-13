/* Test that the link command of the watchOS Simulator names its platform.  */
/* { dg-do link } */
/* { dg-additional-options "-mwatchos-simulator-version-min=9.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version watchos-simulator 9.0 \[0-9\]+(\\.\[0-9\]+)*" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
