/* Test that the version of the SDK from its SDKSettings.json goes to the
   linker for tvOS.  */
/* { dg-do link } */
/* { dg-additional-options "-mtvos-version-min=13.0 -isysroot $srcdir/gcc.target/aarch64/darwin/tvos-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version tvos 13.0 17.5" "sdk version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
