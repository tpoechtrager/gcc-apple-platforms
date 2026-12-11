/* Test that -mtargetos=macos selects macOS, also after the option of another
   platform.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0 -mtargetos=macos13.1" } */

#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif
#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 130100
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif

int dummy;
