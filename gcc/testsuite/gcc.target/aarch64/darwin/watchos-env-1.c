/* Test that WATCHOS_DEPLOYMENT_TARGET selects watchOS when the command line
   has no platform option.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var WATCHOS_DEPLOYMENT_TARGET "10.4" } */

#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 100400
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
