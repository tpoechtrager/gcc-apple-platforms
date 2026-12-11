/* Test that -mtargetos= rejects an OS that is not known.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=darwin13" } */

int dummy;

/* { dg-error "invalid value" "unknown OS" { target *-*-* } 0 } */
