/* Test that the watchOS Simulator is built for the A12 or later. */
/* { dg-do compile } */
/* { dg-options "-mwatchos-simulator-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
