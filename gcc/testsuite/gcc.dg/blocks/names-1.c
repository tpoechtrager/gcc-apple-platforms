/* The invoke functions of blocks are named after the enclosing function as
   in Clang: __f_block_invoke, __f_block_invoke_2, and so on, also for a
   block in a block.  */
/* { dg-do compile } */

void h (void (^) (void));

void
f (int x)
{
  h (^{ (void) x; });
  h (^{ (void) x; h (^{ (void) x; }); });
}

void
k (int x)
{
  h (^{ (void) x; });
}

/* { dg-final { scan-assembler-times {__f_block_invoke:} 1 } } */
/* { dg-final { scan-assembler-times {__f_block_invoke_2:} 1 } } */
/* { dg-final { scan-assembler-times {__f_block_invoke_3:} 1 } } */
/* { dg-final { scan-assembler-times {__k_block_invoke:} 1 } } */
