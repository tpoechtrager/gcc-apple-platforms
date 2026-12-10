/* Test that code for tvOS has no instructions of newer CPUs than the
   oldest Apple TV that tvOS 15 runs on has, unlike the default of the
   macOS configuration.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a" } } */
