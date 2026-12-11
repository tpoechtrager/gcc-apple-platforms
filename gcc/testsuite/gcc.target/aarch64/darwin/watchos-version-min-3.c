/* Test that a macOS version on the same command line does not become the
   watchOS deployment target.  */
/* { dg-do compile } */
/* { dg-options "-mmacosx-version-min=12.0 -mwatchos-version-min=9.2" } */

#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 90200
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on watchOS"
#endif

int dummy;
