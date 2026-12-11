/* Test that the iOS Simulator is built for the M1, as Clang does, and that the
   default of macOS is not affected by the default for iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-simulator-version-min=13.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
