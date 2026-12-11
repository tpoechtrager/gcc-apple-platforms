/* Test that -march selects the architecture and no default CPU is added.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0 -march=armv8.2-a" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.2-a" } } */
/* { dg-final { scan-assembler-not "crypto" } } */
