/* Test that the link command tells ld64 the platform and the version.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 13.0.0 \[0-9\]+(\\.\[0-9\]+)*" "ios" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version macos|-macosx_version_min" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
