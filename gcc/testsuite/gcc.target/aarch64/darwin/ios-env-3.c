/* Test that MACOSX_DEPLOYMENT_TARGET keeps macOS when
   IPHONEOS_DEPLOYMENT_TARGET is also set.  */
/* { dg-do compile } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "16.4" } */
/* { dg-set-compiler-env-var MACOSX_DEPLOYMENT_TARGET "13.0" } */

#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif
#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 130000
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif

int dummy;
