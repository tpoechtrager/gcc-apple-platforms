/* Test that the assembler accepts the build version of tvOS, for which it
   gets the platform from the options of the compiler, without a warning.  */
/* { dg-do assemble } */
/* { dg-options "-mtvos-version-min=15.4.1" } */

int dummy;
