/* Test that the assembler accepts the build version of Mac Catalyst, for
   which it gets the platform from the options of the compiler, without a
   warning.  */
/* { dg-do assemble { target lp64 } } */
/* { dg-options "-mtargetos=ios14.1-macabi" } */

int dummy;
