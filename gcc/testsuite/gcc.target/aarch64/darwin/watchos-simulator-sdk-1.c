/* Test that the SDK of the watchOS Simulator selects the simulator for
   -mwatchos-version-min=, and gives its version to the linker.  */
/* { dg-do link } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-additional-options "-mwatchos-version-min=9.0 -isysroot $srcdir/gcc.target/aarch64/darwin/watchos-simulator-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version watchos-simulator 9.0 10.5" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-platform_version watchos 9" "device" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
