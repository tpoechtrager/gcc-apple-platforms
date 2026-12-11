/* Test a switch with a jump table in non-PIC Thumb-2 code.  The table of
   addresses lost the Thumb bit in the linker.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2 -mthumb -static" } */

#include "../../../gcc.c-torture/execute/pr48809.c"
