/* Test that -mtargetos= selects iOS and its version, like the option of the
   platform does.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios13.2" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 130200
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for the device"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on iOS"
#endif

int dummy;
