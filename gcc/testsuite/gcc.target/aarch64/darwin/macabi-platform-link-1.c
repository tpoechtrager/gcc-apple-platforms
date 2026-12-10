/* Test that the link command names the Mac Catalyst platform and the version
   of the SDK that its map gives.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=ios14.1-macabi -isysroot $srcdir/gcc.target/aarch64/darwin/macos-old-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version mac-catalyst 14.1 18.0" "mac-catalyst" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
