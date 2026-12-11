/* Test that code for iOS 26 is built for the A12, as Clang does, because iOS
   26 does not run on the A10.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
