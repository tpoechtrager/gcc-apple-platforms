/* Test that the last platform option wins when -mtargetos= is one of them.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=12.0 -mtargetos=tvos15 -mtvos-version-min=16" } */

#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 160000
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on tvOS"
#endif

int dummy;
