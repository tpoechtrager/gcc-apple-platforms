/* Test that the tvOS Simulator is built for the M1, as Clang does.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-simulator-version-min=15.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
