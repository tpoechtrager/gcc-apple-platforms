/* Test that MACOSX_DEPLOYMENT_TARGET keeps the configured platform when
   a second deployment target is set in the environment.  */
/* { dg-do compile } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "16.4" } */
/* { dg-set-compiler-env-var MACOSX_DEPLOYMENT_TARGET "13.0" } */

#ifdef __ILP32__
# if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 50000
#  error "the default watchOS deployment target changed"
# endif
#else
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif
#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 130000
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif
#endif

int dummy;
