// Test that -fclang-abi-compat=4 takes a copy constructor or copy assignment
// operator whose parameter is not a reference to const as not trivial, as
// Clang 14 and older do.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4 -fdump-tree-gimple" }

struct A { int *p; A (A &) = default; };
struct C : A { };
struct D { A m; };
struct E { int *p; E (E &) = delete; E (E &&) = default; };
struct F { int *p; F (const F &) = default; };
struct G { int *p; G &operator= (G &) = default; };

static_assert (!__is_trivially_constructible (A, A &), "A");
static_assert (!__is_trivially_constructible (C, C &), "C");
static_assert (!__is_trivially_constructible (D, D &), "D");
static_assert (__is_trivially_constructible (F, const F &), "F");
static_assert (!__is_trivially_assignable (G &, G &), "G");

void fa (A) {}
void fc (C) {}
void fd (D) {}
void fe (E) {}
void ff (F) {}

// By reference: { dg-final { scan-tree-dump {void fa \(struct A & } "gimple" } }
// { dg-final { scan-tree-dump {void fc \(struct C & } "gimple" } }
// { dg-final { scan-tree-dump {void fd \(struct D & } "gimple" } }
// { dg-final { scan-tree-dump {void fe \(struct E & } "gimple" } }
// By value: { dg-final { scan-tree-dump {void ff \(struct F } "gimple" } }
