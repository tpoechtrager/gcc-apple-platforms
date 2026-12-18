/* Test that SDKROOT and TVOS_DEPLOYMENT_TARGET select the tvOS Simulator with
   its SDK: tools that link do not pass the compiler options on.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var TVOS_DEPLOYMENT_TARGET "13.0" } */
/* { dg-set-compiler-env-var SDKROOT "$srcdir/gcc.target/aarch64/darwin/tvos-simulator-sdk" } */

#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 130000
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
