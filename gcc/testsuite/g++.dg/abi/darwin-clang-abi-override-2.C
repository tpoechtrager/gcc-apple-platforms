// Test that the last -fclang-abi-compat option wins, whatever default GCC was
// configured with.  A class with a move constructor is passed by
// value, as Clang 4 does.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=latest -fclang-abi-compat=4 -fdump-tree-gimple" }

struct C { int *p; C (C &&); };

void f (C) {}

// { dg-final { scan-tree-dump {void f \(struct C D} "gimple" } }
