/* Test that -arch armv7s is accepted and that the assembler gets it, and
   that the architecture of the processor options does not change that of
   -march=armv7.  */
/* { dg-do assemble } */
/* { dg-additional-options "-arch armv7s -###" } */

int dummy;

/* { dg-message " -arch armv7s " "assembler" { target *-*-* } 0 } */
/* { dg-bogus "does not support" "arch" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
