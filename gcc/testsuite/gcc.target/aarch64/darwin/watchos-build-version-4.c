/* Test that the assembler takes the platform of the watchOS Simulator from the
   options of the compiler: it reports the build version of another platform
   than its own as a warning.  */
/* { dg-do assemble } */
/* { dg-options "-mwatchos-simulator-version-min=10.4.1" } */

int dummy;
