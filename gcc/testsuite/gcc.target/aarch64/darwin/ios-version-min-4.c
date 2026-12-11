/* Test that -miphoneos-version-min= is the same as -mios-version-min=, that
   a major number alone is enough, and that the last option wins.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=12.0 -miphoneos-version-min=15" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 150000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
