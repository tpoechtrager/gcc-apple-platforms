/* Test that -arch armv7 is accepted and that the assembler gets it.  */
/* { dg-do assemble } */
/* { dg-additional-options "-arch armv7 -###" } */

int dummy;

/* { dg-message " -arch armv7 " "assembler" { target *-*-* } 0 } */
/* { dg-bogus "does not support" "arch" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
