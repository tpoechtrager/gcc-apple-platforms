/* Test that the link command of the visionOS Simulator names its platform.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=xros2.3-simulator -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version xros-simulator 2.3 \[0-9\]+(\\.\[0-9\]+)*" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios|tvos)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
