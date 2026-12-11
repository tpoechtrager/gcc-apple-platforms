/* Test that -mmacos-version-min= is the same option as
   -mmacosx-version-min=, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-mmacos-version-min=12.0" } */

#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 120000
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif

int dummy;
