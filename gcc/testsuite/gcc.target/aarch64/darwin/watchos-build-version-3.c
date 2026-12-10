/* Test that the assembler accepts the build version of watchOS, for which it
   gets the platform from the options of the compiler, without a warning.  */
/* { dg-do assemble } */
/* { dg-options "-mwatchos-version-min=10.4.1" } */

int dummy;
