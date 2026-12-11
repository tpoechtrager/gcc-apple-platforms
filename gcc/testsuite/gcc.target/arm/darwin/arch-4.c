/* Test that a processor option other than armv7s keeps the architecture
   armv7 for the assembler.  */
/* { dg-do assemble } */
/* { dg-additional-options "-arch armv7s -mcpu=cortex-a9 -###" } */

int dummy;

/* { dg-message " -arch armv7 " "assembler" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
