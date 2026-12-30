/* { dg-do compile { target lp64 } } */
/* { dg-options "-arch arm64 -mabi=ilp32" } */
/* The quoted names may be coloured: this error comes before the diagnostic
   options take effect.  */
/* { dg-error "-arch arm64\[^\n\]*conflicts with\[^\n\]*-mabi=ilp32" "" { target *-*-* } 0 } */
