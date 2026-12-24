/* Without .loc support in the assembler, the compiler writes the DWARF 5
   line table and its strings itself.  The section of the strings needs a
   Mach-O name.  */
/* { dg-do compile } */
/* { dg-options "-g -gdwarf-5 -gno-as-loc-support" } */

int
f (int x)
{
  return x + 1;
}

/* { dg-final { scan-assembler "__DWARF,__debug_line_str,regular,debug" } } */
