/* Test that the iOS Simulator is built for the A12 or later, and that the
   default of macOS is not affected by the default for iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-simulator-version-min=13.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
