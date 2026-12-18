/* Test that the SDK of the device does not select the simulator.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-options "-mios-version-min=13.0 -isysroot $srcdir/gcc.target/aarch64/darwin/ios-sdk" } */

#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for the device"
#endif

int dummy;
