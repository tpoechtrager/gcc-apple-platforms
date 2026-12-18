/* Test that the deployment targets of two platforms in the environment are
   an error, as for Clang.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var WATCHOS_DEPLOYMENT_TARGET "10.4" } */
/* { dg-set-compiler-env-var IPHONEOS_DEPLOYMENT_TARGET "9.0" } */

int dummy;

/* { dg-error "conflicting deployment targets" "" { target *-*-* } 0 } */
