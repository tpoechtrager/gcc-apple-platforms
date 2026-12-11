/* Test that -mcpu=swift gives the assembler the architecture armv7s.  */
/* { dg-do assemble } */
/* { dg-additional-options "-mcpu=swift -###" } */

int dummy;

/* { dg-message " -arch armv7s " "assembler" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
