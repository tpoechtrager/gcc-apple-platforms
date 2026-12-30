/* { dg-do compile { target lp64 } } */
/* { dg-options "-arch arm64_32 -mabi=lp64" } */
/* The quoted names may be coloured: this error comes before the diagnostic
   options take effect.  */
/* { dg-error "-arch arm64_32\[^\n\]*conflicts with\[^\n\]*-mabi=lp64" "" { target *-*-* } 0 } */
