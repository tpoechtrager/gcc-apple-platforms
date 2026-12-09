/* Test that the simulator gets the version of the SDK as well, and that a
   SDK without a version file gives 0.0 as before.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-simulator-version-min=14.0 -isysroot $srcdir/gcc.target/aarch64/darwin/ios-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios-simulator 14.0 17.5" "simulator" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
