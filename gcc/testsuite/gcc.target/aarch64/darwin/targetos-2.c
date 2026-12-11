/* Test that -mtargetos= with the simulator environment selects the
   simulator of the platform.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=tvos15.4-simulator" } */

#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 150400
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif

int dummy;
