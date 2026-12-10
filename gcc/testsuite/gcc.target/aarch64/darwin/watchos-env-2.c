/* Test that an option wins over WATCHOS_DEPLOYMENT_TARGET, also the option of
   another platform.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=9.0" } */
/* { dg-set-compiler-env-var WATCHOS_DEPLOYMENT_TARGET "10.4" } */

#ifdef __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ is defined on iOS"
#endif
#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 90000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
