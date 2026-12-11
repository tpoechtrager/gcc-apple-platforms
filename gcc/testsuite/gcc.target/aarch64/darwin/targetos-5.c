/* Test that -mtargetos= needs a version.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios" } */

int dummy;

/* { dg-error "invalid value" "" { target *-*-* } 0 } */
