// The debug info describes a block pointer as a block structure, and a
// __block variable has the type of its value.
// { dg-do compile }
// { dg-options "-g -gdwarf-4 -gno-strict-dwarf -dA -std=c++11" }
// { dg-skip-if "debug info of LTO" { *-*-* } { "-flto" } { "" } }

int use (int (^) (int));

int
f (int k)
{
  __block int y = 4;
  int (^blk) (int) = ^(int a) { y += a; return a + k + y; };
  return use (blk);
}

// { dg-final { scan-assembler {(DW_AT_name: "__FuncPtr"|\.ascii "__FuncPtr\\0"[^\n]*DW_AT_name)} } }
// { dg-final { scan-assembler {(DW_AT_name: "__block_descriptor"|\.ascii "__block_descriptor\\0"[^\n]*DW_AT_name)} } }
// { dg-final { scan-assembler {DW_AT_APPLE_block} } }
// The value of y is found through the forwarding pointer, in f and in the
// call operator.
// { dg-final { scan-assembler-times {DW_OP_deref} 5 } }
