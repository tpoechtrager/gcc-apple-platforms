/* Test that code for watchOS has no instructions of newer CPUs than the
   generic ARMv8-A, unlike the default of the macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a" } } */
