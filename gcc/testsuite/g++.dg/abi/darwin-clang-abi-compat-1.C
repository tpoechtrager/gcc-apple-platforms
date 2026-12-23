// Test that -fclang-abi-compat=4 passes a class with a move constructor or move
// assignment operator in registers, as Clang 4 does.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4 -fdump-tree-gimple" }

struct A { int *p; A (const A &) = default; A (A &&); };
struct B { int *p; B (B &&) = default; };
struct C { int *p; C (C &&); };
struct D { int *p; D (const D &) = delete; D (D &&) = delete; };
struct E { int *p; E &operator= (E &&); E (const E &) = default; };
struct F { C c; };
struct G { int *p; G (const G &); };
struct H { int *p; ~H (); };

void fa (A) {}
void fb (B) {}
void fc (C) {}
void fd (D) {}
void fe (E) {}
void ff (F) {}
void fg (G) {}
void fh (H) {}

// By value: { dg-final { scan-tree-dump {void fa \(struct A } "gimple" } }
// { dg-final { scan-tree-dump {void fb \(struct B } "gimple" } }
// { dg-final { scan-tree-dump {void fc \(struct C } "gimple" } }
// { dg-final { scan-tree-dump {void fd \(struct D } "gimple" } }
// { dg-final { scan-tree-dump {void fe \(struct E } "gimple" } }
// { dg-final { scan-tree-dump {void ff \(struct F } "gimple" } }
