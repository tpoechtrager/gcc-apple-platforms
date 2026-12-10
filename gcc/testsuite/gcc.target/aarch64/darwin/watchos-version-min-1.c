/* Test that -mwatchos-version-min= selects watchOS and defines the version
   macros.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-version-min=10.2" } */

#ifndef __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ is not defined"
#endif
#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 100200
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif
#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 100200
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on watchOS"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on watchOS"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for the device"
#endif

int dummy;
