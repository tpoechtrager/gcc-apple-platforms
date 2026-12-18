/* Test that the SDK of the tvOS Simulator selects the simulator for
   -mtvos-version-min=, and gives its version to the linker.  */
/* { dg-do link } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-additional-options "-mtvos-version-min=13.0 -isysroot $srcdir/gcc.target/aarch64/darwin/tvos-simulator-sdk -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version tvos-simulator 13.0 17.5" "simulator" { target *-*-* } 0 } */
/* { dg-bogus "-platform_version tvos 13" "device" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
