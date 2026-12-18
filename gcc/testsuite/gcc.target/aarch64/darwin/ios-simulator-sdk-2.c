/* Test that SDKROOT and IPHONEOS_DEPLOYMENT_TARGET select the iOS Simulator
   with its SDK: tools that link do not pass the compiler options on.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "13.0" } */
/* { dg-set-compiler-env-var SDKROOT "$srcdir/gcc.target/aarch64/darwin/ios-simulator-sdk" } */

#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 130000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
