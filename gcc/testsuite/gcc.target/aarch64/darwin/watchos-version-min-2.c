/* Test that a major number alone is enough for -mwatchos-version-min=, and
   that the last platform option wins, also over an iOS one.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=9.0 -mwatchos-version-min=9.0 -mwatchos-version-min=10" } */

#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 100000
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on watchOS"
#endif

int dummy;
