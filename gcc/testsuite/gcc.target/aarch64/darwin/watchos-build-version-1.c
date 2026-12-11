/* Test that the assembly file of watchOS says which platform it is for.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-version-min=10.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version watchos, +10, 0" } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version macos|build_version ios" } } */
