/* Test that macOS keeps the M1 as its default CPU, without the default for
   iOS.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-mmacosx-version-min=12.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
/* { dg-final { scan-assembler-not "crypto" } } */
