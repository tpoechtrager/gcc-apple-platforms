/* Test that iOS 12 and later use the build version directive.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=12.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version ios, +12, 0" } } */
/* { dg-final { scan-assembler-not "ios_version_min" } } */
