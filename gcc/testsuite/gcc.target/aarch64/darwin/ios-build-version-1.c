/* Test that the assembly file says which platform it is for.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version ios, +13, 0" } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version macos" } } */
