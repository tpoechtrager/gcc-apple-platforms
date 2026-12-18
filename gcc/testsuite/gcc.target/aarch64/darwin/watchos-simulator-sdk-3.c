/* Test that the SDK of the watchOS Simulator does not turn the platform of
   another OS into a simulator, and that the SDK of the device does not select
   the simulator.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-options "-mios-version-min=9.0 -isysroot $srcdir/gcc.target/aarch64/darwin/watchos-simulator-sdk" } */

#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for iOS"
#endif
#ifndef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is not defined"
#endif

int dummy;
