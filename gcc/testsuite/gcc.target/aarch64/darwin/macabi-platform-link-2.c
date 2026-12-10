/* Test that the version of a macOS SDK that the map gives as it is, goes to
   the linker unchanged.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=ios15-macabi -isysroot $srcdir/gcc.target/aarch64/darwin/macos-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version mac-catalyst 15.0.0 27.3" "same version" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
