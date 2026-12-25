/* Test the directive for the version for watchOS 5 and later.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -mwatchos-version-min=5.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version +watchos, +5, 0" } } */
