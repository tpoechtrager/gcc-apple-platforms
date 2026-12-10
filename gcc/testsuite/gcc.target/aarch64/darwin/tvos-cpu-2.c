/* Test that the tvOS Simulator is built for the A12 or later. */
/* { dg-do compile } */
/* { dg-options "-mtvos-simulator-version-min=15.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
