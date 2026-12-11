/* Test that the platform is iOS when the command line names none: there is
   no macOS for this target.  */
/* { dg-do compile } */

int dummy;

/* { dg-final { scan-assembler "\\.ios_version_min +6, 0" { target { ! armv6*-*-* } } } } */
/* { dg-final { scan-assembler "\\.ios_version_min +4, 2" { target { armv6*-*-* } } } } */
/* { dg-final { scan-assembler-not "macosx_version_min|build_version" } } */
