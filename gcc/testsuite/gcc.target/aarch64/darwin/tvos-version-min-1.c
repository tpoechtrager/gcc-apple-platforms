/* Test that -mtvos-version-min= selects tvOS and defines the version macros.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.2" } */

#ifndef __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ is not defined"
#endif
#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 150200
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif
#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 150200
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on tvOS"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on tvOS"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for the device"
#endif

int dummy;
