/* Test that the linker gets 0.0 for a sysroot without SDKSettings.json.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=ios15-macabi -isysroot $srcdir/gcc.target/aarch64/darwin -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version mac-catalyst 15.0.0 0.0" "no sdk version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
