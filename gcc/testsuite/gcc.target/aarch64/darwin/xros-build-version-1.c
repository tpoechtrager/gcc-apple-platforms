/* Test that the assembly file of visionOS says which platform it is for.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version xros, +2, 0" } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version macos|build_version ios" } } */
