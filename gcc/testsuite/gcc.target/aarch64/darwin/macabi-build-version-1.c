/* Test that the assembly file of Mac Catalyst says which platform it is
   for.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios14.1-macabi" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version macCatalyst, +14, 1" } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version macos|build_version ios" } } */
