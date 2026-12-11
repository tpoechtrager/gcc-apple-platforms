/* Test that the assembly file of tvOS says which platform it is for.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version tvos, +15, 0" } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version macos|build_version ios" } } */
