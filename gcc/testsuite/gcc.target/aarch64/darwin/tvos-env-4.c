/* Test that the deployment targets of two platforms in the environment are
   an error, as for Clang.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var TVOS_DEPLOYMENT_TARGET "16.4" } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "14.0" } */

int dummy;

/* { dg-error "conflicting deployment targets" "" { target *-*-* } 0 } */
