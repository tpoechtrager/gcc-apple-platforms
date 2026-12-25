// A block pointer parameter is mangled like Clang does.
// { dg-do compile }

void f (void (^) (int)) { }
int g (int (^) (int, char *)) { return 0; }
typedef void (^B) (void);
void h (B const &) { }
void i (B const *, B) { }

// { dg-final { scan-assembler "_Z1fU13block_pointerFviE" } }
// { dg-final { scan-assembler "_Z1gU13block_pointerFiiPcE" } }
// { dg-final { scan-assembler "_Z1hRKU13block_pointerFvvE" } }
// { dg-final { scan-assembler "_Z1iPKU13block_pointerFvvES0_" } }
