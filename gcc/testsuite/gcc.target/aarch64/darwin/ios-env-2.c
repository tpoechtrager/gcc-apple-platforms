/* Test that an option wins over IPHONEOS_DEPLOYMENT_TARGET.  */
/* { dg-do compile } */
/* { dg-options "-mmacosx-version-min=12.0" } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "16.4" } */

#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif
#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 120000
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif

int dummy;
