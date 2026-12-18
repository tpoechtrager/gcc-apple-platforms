/* Test that -g works: the debug sections use the data directives that the
   assembler of Darwin has.  */
/* { dg-do compile } */
/* { dg-options "-g -O0 -static" } */

int f (int x)
{
  return x + 1;
}

/* { dg-final { scan-assembler "__DWARF,__debug_info" } } */
/* { dg-final { scan-assembler-not "\\.2byte|\\.4byte|\\.8byte" } } */
