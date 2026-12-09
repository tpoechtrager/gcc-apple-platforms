/* Test that an explicit CPU wins over the default for iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0 -mcpu=apple-a12" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
