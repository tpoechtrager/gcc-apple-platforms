/* Test that the assembler gets the explicit deployment target.  */
/* { dg-do assemble } */
/* { dg-additional-options "-mios-version-min=10.3 -###" } */

int dummy;

/* { dg-message "-arch armv(6|7s?) .-mios-version-min=10.3. -o" "explicit" { target *-*-* } 0 } */
/* { dg-bogus "-mmacosx-version-min=10.3" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
