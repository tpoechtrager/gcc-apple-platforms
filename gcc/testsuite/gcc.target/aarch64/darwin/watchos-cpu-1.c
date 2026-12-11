/* Test that code for watchOS is built for the S9, as Clang does, unlike the
   default of the macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.6-a" } } */
