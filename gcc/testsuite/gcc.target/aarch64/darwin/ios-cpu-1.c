/* Test that code for iOS has no instructions of newer CPUs than those of the
   oldest iPhone that iOS 13 runs on, unlike the default of the macOS
   configuration.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a" } } */
