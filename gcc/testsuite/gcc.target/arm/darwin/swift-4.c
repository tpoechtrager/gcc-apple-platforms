/* Test that -arch armv7s selects the CPU swift, which is tuned as the
   Cortex-A15 and has the architecture armv7s.  */
/* { dg-do assemble } */
/* { dg-additional-options "-arch armv7s -###" } */

int dummy;

/* { dg-message "-mcpu=swift" "CPU of -arch armv7s" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
