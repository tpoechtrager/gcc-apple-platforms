/* Test that -miphonesimulator-version-min= is the same option as
   -mios-simulator-version-min=, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-miphonesimulator-version-min=14.0" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 140000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif

int dummy;
