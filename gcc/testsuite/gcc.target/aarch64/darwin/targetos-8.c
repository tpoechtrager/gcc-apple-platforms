/* Test that -mtargetos= rejects an environment that the OS does not have.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=tvos15-macabi" } */

int dummy;

/* { dg-error "invalid value" "environment of another OS" { target *-*-* } 0 } */
