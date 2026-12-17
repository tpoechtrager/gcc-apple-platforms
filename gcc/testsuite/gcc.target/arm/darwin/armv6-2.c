/* Test that 16-bit Thumb, the only one that armv6 has, gives an error.  */
/* { dg-do compile } */
/* { dg-additional-options "-arch armv6 -mthumb" } */

int dummy;

/* { dg-error "16-bit Thumb is not supported" "thumb" { target *-*-* } 0 } */
