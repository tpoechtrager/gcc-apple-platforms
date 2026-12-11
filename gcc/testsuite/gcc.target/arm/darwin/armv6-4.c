/* Test that -march=armv6k selects ARM mode, and that the assembler gets
   -arch armv6.  */
/* { dg-do assemble } */
/* { dg-additional-options "-march=armv6k+fp -###" } */

int dummy;

/* { dg-message " -marm" "mode" { target *-*-* } 0 } */
/* { dg-message "-arch armv6 .-mios-version-min" "assembler" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
