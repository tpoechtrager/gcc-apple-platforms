/* Test that SDKROOT and WATCHOS_DEPLOYMENT_TARGET select the watchOS
   Simulator with its SDK: tools that link do not pass the compiler options
   on.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var WATCHOS_DEPLOYMENT_TARGET "9.0" } */
/* { dg-set-compiler-env-var SDKROOT "$srcdir/gcc.target/aarch64/darwin/watchos-simulator-sdk" } */

#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 90000
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
