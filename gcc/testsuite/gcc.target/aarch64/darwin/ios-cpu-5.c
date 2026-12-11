/* Test that code for iOS 18 is built for the A10, as Clang does, because iOS
   18 does not run on the A7.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=18.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a\\+rdm\\+crc\\+crypto" } } */
