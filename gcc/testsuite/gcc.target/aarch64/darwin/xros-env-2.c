/* Test that the deployment targets of visionOS and another platform in the
   environment are an error.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-set-compiler-env-var XROS_DEPLOYMENT_TARGET "2.4" } */
/* { dg-set-compiler-env-var WATCHOS_DEPLOYMENT_TARGET "10.0" } */
/* { dg-set-compiler-env-var TVOS_DEPLOYMENT_TARGET "17.0" } */

int dummy;

/* { dg-error "conflicting deployment targets" "" { target *-*-* } 0 } */
