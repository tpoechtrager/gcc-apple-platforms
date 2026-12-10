/* Test that code for visionOS is built for the A12 or later, as Clang
   does, not for the M1 of the macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
