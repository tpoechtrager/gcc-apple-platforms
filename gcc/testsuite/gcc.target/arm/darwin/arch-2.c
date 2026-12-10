/* Test that the architectures of other targets are not accepted.  */
/* { dg-do compile } */
/* { dg-additional-options "-arch arm64" } */

int dummy;

/* { dg-warning "does not support Arm64" "arm64" { target *-*-* } 0 } */
