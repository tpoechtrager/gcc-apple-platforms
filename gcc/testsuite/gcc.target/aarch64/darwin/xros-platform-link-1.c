/* Test that the link command names the visionOS platform and the version of
   the SDK from its SDKSettings.json.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=xros2 -isysroot $srcdir/gcc.target/aarch64/darwin/xros-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version xros 2.0.0 2.5" "xros" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version (macos|ios|tvos)|-macosx_version_min" "other platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
