/* Test that the version of the SDK from its SDKSettings.json goes to the
   linker for watchOS.  */
/* { dg-do link } */
/* { dg-additional-options "-mwatchos-version-min=9.0 -isysroot $srcdir/gcc.target/aarch64/darwin/watchos-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version watchos 9.0 10.5" "sdk version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
