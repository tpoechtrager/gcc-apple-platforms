/* Test that -mtune does not replace the default CPU for iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0 -mtune=cortex-a57" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8-a\\+crypto" } } */
