/* Test that -mios-version-min= sets the version of the object, and that the
   platform directive before iOS 12 is the one that makes LC_VERSION_MIN.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=9.3" } */

int dummy;

/* { dg-final { scan-assembler "\\.ios_version_min +9, 3" } } */
/* { dg-final { scan-assembler-not "build_version" } } */
