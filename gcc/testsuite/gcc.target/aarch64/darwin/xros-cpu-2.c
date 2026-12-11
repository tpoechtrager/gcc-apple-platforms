/* Test that the visionOS Simulator is built for the M1, as Clang does.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.0-simulator" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
