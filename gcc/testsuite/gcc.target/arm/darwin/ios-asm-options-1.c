/* Test that the assembler gets the version option of the platform of the
   target, never the one of macOS, with the default deployment target and with
   an explicit one.  */
/* { dg-do assemble } */
/* { dg-additional-options "-###" } */

int dummy;

/* { dg-message "-arch armv\[67\] .-mios-version-min=(6.0|4.2). -o" "default" { target *-*-* } 0 } */
/* { dg-bogus "-arch armv\[67\] .*-mmacosx-version-min" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
