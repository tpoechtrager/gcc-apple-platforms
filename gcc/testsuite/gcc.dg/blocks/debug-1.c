/* The debug info describes a block as a debugger needs it: the type of a
   block pointer is a block structure, the invoke function has the block as
   an artificial parameter, and the variables that the block captures are
   variables of the invoke function.  A __block variable has the type of its
   value.  */
/* { dg-do compile } */
/* { dg-options "-g -gdwarf-4 -gno-strict-dwarf -dA" } */
/* { dg-skip-if "debug info of LTO" { *-*-* } { "-flto" } { "" } } */

int use (int (^) (int));

int
f (int k, long l)
{
  int x = 3;
  __block int y = 4;
  int (^blk) (int) = ^(int a) { y += a; return a + x + k + (int) l + y; };
  return use (blk);
}

/* { dg-final { scan-assembler {(DW_AT_name: "__f_block_invoke"|\.ascii "__f_block_invoke\\0"[^\n]*DW_AT_name)} } } */
/* { dg-final { scan-assembler {(DW_AT_name: "\.block_descriptor"|\.ascii "\.block_descriptor\\0"[^\n]*DW_AT_name)} } } */
/* { dg-final { scan-assembler {(DW_AT_name: "__block_descriptor"|\.ascii "__block_descriptor\\0"[^\n]*DW_AT_name)} } } */
/* { dg-final { scan-assembler {DW_AT_name: "__FuncPtr"} } } */
/* { dg-final { scan-assembler {DW_AT_APPLE_block} } } */
/* The names of the variables of f, of the captured variables in the invoke
   function, and of the members of the block literal.  */
/* { dg-final { scan-assembler-times {\.ascii "k\\0"[^\n]*DW_AT_name} 3 } } */
/* { dg-final { scan-assembler-times {\.ascii "x\\0"[^\n]*DW_AT_name} 3 } } */
/* { dg-final { scan-assembler-times {\.ascii "y\\0"[^\n]*DW_AT_name} 3 } } */
/* { dg-final { scan-assembler-times {\.ascii "l\\0"[^\n]*DW_AT_name} 3 } } */
