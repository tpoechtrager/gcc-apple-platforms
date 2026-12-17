// The invoke functions of blocks are named after the mangled name of the
// enclosing function as in Clang.
// { dg-do compile }

void h (void (^) ());

void
f (int x)
{
  h (^{ (void) x; });
  h (^{ (void) x; });
}

struct S
{
  void m (int x) { h (^{ (void) x; }); }
};

void
k (int x)
{
  S ().m (x);
}

// { dg-final { scan-assembler-times {__Z1fi_block_invoke:} 1 } }
// { dg-final { scan-assembler-times {__Z1fi_block_invoke_2:} 1 } }
// { dg-final { scan-assembler-times {__ZN1S1mEi_block_invoke:} 1 } }
