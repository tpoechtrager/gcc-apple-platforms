/* { dg-do compile } */
/* { dg-options "-arch arm64 -arch arm64_32" } */
/* The quoted names may be coloured: this error comes before the diagnostic
   options take effect.  */
/* { dg-error "-arch arm64\[^\n\]*conflicts with\[^\n\]*-arch arm64_32" "" { target *-*-* } 0 } */
