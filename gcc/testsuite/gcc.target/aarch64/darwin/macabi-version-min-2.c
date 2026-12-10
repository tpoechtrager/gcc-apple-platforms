/* Test that a macOS version on the same command line does not become the
   Mac Catalyst deployment target, and that the last platform option
   wins.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0 -mmacosx-version-min=12.0 -mtargetos=ios15.2-macabi" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 150200
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ is defined on Catalyst"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on Catalyst"
#endif

int dummy;
