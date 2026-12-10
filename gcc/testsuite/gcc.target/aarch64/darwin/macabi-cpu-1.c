/* Test that Mac Catalyst keeps the default CPU of the macOS
   configuration, not the one for iOS.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios15.0-macabi" } */

int dummy;

/* { dg-final { scan-assembler "\\.arch armv8.5-a" } } */
