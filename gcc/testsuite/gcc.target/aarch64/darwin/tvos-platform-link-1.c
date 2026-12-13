/* Test that the link command names the tvOS platform and the version.  */
/* { dg-do link } */
/* { dg-additional-options "-mtvos-version-min=15 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version tvos 15.0.0 \[0-9\]+(\\.\[0-9\]+)*" "tvos" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
