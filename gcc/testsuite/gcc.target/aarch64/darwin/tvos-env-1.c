/* Test that TVOS_DEPLOYMENT_TARGET selects tvOS when the command line has no
   platform option.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var TVOS_DEPLOYMENT_TARGET "16.4" } */

#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 160400
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
