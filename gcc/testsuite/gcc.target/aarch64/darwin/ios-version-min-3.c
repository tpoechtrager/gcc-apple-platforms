/* Test that iOS 10 is not taken for macOS 10, which has a legacy encoding of
   the version.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=10.3" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 100300
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
