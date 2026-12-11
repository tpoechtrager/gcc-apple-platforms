/* Test that an explicit CPU wins over the default CPU of -arch armv7s.  */
/* { dg-do assemble } */
/* { dg-additional-options "-arch armv7s -mcpu=cortex-a8 -###" } */

int dummy;

/* { dg-bogus "-mcpu=swift" "no default CPU of armv7s" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
