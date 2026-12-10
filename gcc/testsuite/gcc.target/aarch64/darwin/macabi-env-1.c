/* Test that the option for Mac Catalyst wins over the environment, and that
   the iOS Simulator SDK does not turn it into the simulator.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios15.2-macabi -isysroot $srcdir/gcc.target/aarch64/darwin/ios-simulator-sdk" } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "17.0" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 150200
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for Catalyst"
#endif

int dummy;
