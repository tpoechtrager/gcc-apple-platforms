// A block pointer parameter is mangled like Clang does.
// { dg-do compile }

void f (void (^) (int)) { }
int g (int (^) (int, char *)) { return 0; }

// { dg-final { scan-assembler "_Z1fU13block_pointerFviE" } }
// { dg-final { scan-assembler "_Z1gU13block_pointerFiiPcE" } }
