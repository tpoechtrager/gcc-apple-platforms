/* Test that code for tvOS is built for the A7, as Clang does, unlike the
   default of the macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a\\+crypto" } } */
