/* Test that -mios-simulator-version-min= selects the iOS Simulator.  */
/* { dg-do compile } */
/* { dg-options "-mios-simulator-version-min=14.0" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 140000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on iOS"
#endif

int dummy;
