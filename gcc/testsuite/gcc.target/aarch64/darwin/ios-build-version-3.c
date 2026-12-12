/* Test that the assembler takes the platform of the iOS Simulator from the
   options of the compiler: it reports the build version of another platform
   than its own as a warning.  */
/* { dg-do assemble { target lp64 } } */
/* { dg-options "-mios-simulator-version-min=14.5.1" } */

int dummy;
