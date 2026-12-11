/* Test that the platform of armv7k is watchOS when the command line names none, and
   that the directive for the version is the one that the loaders of watchOS before 5
   understand.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k" } */

int dummy;

/* { dg-final { scan-assembler "\\.watchos_version_min +2, 0" } } */
/* { dg-final { scan-assembler-not "build_version|macosx_version_min|ios_version_min" } } */
