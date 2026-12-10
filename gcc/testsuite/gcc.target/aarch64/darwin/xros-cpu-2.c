/* Test that the visionOS Simulator is built for the A12 or later. */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.0-simulator" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.3-a" } } */
