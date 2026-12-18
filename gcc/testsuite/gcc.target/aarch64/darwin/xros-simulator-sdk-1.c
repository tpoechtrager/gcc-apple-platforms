/* Test that the SDK of the visionOS Simulator selects the simulator for
   -mtargetos=xros, and gives its version to the linker.  */
/* { dg-do link } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-additional-options "-mtargetos=xros2.0 -isysroot $srcdir/gcc.target/aarch64/darwin/xros-simulator-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version xros-simulator 2.0 2.5" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-platform_version xros 2" "device" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
