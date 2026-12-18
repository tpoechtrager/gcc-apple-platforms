/* Test that MACOSX_DEPLOYMENT_TARGET keeps macOS when a second deployment
   target is set in the environment.  A compiler configured for a triple
   with a platform, such as arm64_32-apple-watchos, keeps that platform and
   ignores the variables of other platforms; aarch64-darwin.exp checks
   that.  */
/* { dg-do compile } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "16.4" } */
/* { dg-set-compiler-env-var MACOSX_DEPLOYMENT_TARGET "13.0" } */

#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#ifdef __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ is defined on macOS"
#endif
#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ != 130000
# error "wrong value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif
#endif

int dummy;
