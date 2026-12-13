/* Test that the link command gets the platform of -mtargetos=.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=tvos15.2-simulator -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version tvos-simulator 15.2 \[0-9\]+(\\.\[0-9\]+)*" "tvos simulator" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios|tvos )|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
