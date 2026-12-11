/* Test that a double-word move through core registers of a local variable
   in a large frame is compiled in Thumb-2 mode: without ldrd the move is two
   str, which reach down to -255 only.  This ran into an ICE in
   output_move_double.  */
/* { dg-do compile } */
/* { dg-options "-mthumb -O1 -arch armv7" } */

#include "../../../gcc.dg/torture/pr61346.c"
