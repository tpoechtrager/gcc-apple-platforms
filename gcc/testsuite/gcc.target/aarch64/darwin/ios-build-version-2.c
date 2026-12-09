/* Test the build version of the iOS Simulator, with a tiny version number.  */
/* { dg-do compile } */
/* { dg-options "-mios-simulator-version-min=14.5.1" } */

int dummy;

/* { dg-final { scan-assembler "\\.build_version iossimulator, +14, +5, +1" } } */
