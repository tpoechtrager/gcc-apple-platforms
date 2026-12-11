/* Test that the watchOS Simulator is built for the M1, as Clang does.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-simulator-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
