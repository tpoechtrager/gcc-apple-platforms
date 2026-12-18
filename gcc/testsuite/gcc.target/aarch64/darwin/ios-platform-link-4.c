/* Test that the version of the SDK from its SDKSettings.json goes to the
   linker for the iOS platform.  The directory of the test has such a
   file.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13.0 -isysroot $srcdir/gcc.target/aarch64/darwin/ios-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios(-simulator)? 13.0 17.5" "sdk version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
