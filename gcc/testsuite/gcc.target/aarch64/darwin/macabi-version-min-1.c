/* Test that -mtargetos=ios-macabi selects Mac Catalyst and defines the
   macros of iOS.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios14.1-macabi" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 140100
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 140100
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on Catalyst"
#endif
#ifdef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is defined for Catalyst"
#endif

int dummy;
