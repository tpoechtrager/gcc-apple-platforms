/* Test that the link command names the watchOS platform and the version.  */
/* { dg-do link } */
/* { dg-additional-options "-mwatchos-version-min=10 -isysroot $srcdir/gcc.target/aarch64/darwin -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version watchos 10.0.0 \[0-9\]+(\\.\[0-9\]+)*" "watchos" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
