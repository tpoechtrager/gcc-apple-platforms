/* Test that an option wins over TVOS_DEPLOYMENT_TARGET, also the option of
   another platform.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=14.0" } */
/* { dg-set-compiler-env-var TVOS_DEPLOYMENT_TARGET "16.4" } */

#ifdef __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ is defined on iOS"
#endif
#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 140000
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
