/* Test that the linker gets 0.0 for a sysroot without SDKSettings.json.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13.0 -isysroot $srcdir/gcc.target/aarch64/darwin -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios(-simulator)? 13.0 0.0" "no sdk version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
