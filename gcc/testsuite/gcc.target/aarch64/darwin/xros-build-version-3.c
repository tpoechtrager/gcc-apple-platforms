/* Test that the assembler accepts the build version of visionOS, for which
   it gets the platform from the options of the compiler, without a
   warning.  */
/* { dg-do assemble } */
/* { dg-options "-mtargetos=xros2.1.1" } */

int dummy;
