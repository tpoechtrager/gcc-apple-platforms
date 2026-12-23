/* Test that the assembler accepts the build version of iOS, for which it
   gets the platform from the options of the compiler, without a warning.  */
/* { dg-do assemble { target lp64 } } */
/* { dg-options "-mios-version-min=14.5.1" } */

int dummy;
