/* Test that XROS_DEPLOYMENT_TARGET selects visionOS when the command line has
   no platform option.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var XROS_DEPLOYMENT_TARGET "2.4" } */

#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 20400
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif

int dummy;
