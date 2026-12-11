/* Test that code for iOS 25.9 is built for the A10, the newest CPU that the
   versions before iOS 26 run on in Clang.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=25.9" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a\\+rdm\\+crc\\+crypto" } } */
