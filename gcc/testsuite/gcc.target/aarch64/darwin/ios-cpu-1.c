/* Test that code for iOS 13 is built for the A7, the oldest CPU that iOS 13
   runs on, as Clang does, unlike the default of the macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a\\+crypto" } } */
