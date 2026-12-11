/* Test that an explicit CPU wins over the default for tvOS. */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0 -mcpu=apple-a12" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
