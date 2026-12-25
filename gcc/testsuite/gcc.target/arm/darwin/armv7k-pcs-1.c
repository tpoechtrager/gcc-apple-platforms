/* Test that armv7k needs the hard-float calling convention.  */
/* { dg-do compile } */
/* { dg-options "-mabi=aapcs16 -mfloat-abi=softfp" } */

int dummy;

/* { dg-error "requires '-mfloat-abi=hard'" "" { target *-*-* } 0 } */
