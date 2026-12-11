/* Test that -mtargetos=xros selects visionOS and defines the version macro,
   the only one that Clang defines.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.1" } */

#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 20100
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for the device"
#endif

int dummy;
