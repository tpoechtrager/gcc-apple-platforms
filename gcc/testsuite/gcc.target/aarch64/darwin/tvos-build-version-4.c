/* Test that the assembler takes the platform of the tvOS Simulator from the
   options of the compiler: it reports the build version of another platform
   than its own as a warning.  */
/* { dg-do assemble } */
/* { dg-options "-mtvos-simulator-version-min=15.4.1" } */

int dummy;
