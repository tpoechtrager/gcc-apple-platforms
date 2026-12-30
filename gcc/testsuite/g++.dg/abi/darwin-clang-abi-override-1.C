// Test that the last -fclang-abi-compat option wins, whatever default GCC was
// configured with.  A class with a move constructor is passed by
// reference, as current Clang does.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4 -fclang-abi-compat=latest -fdump-tree-gimple" }

struct C { int *p; C (C &&); };

void f (C) {}

// { dg-final { scan-tree-dump {void f \(struct C \& } "gimple" } }
