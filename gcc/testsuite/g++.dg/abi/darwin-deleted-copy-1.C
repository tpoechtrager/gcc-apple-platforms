// Test that a class is passed and returned by reference when a base or member
// deletes all of its implicit copy and move constructors, as in Clang, and by
// value when one of them is left.
// { dg-do compile { target { *-*-darwin* && c++17 } } }
// { dg-options "-O2 -fdump-tree-gimple -fdump-tree-optimized" }

struct C0 { char p; private: C0 (const C0 &) = default; };
struct C1 : C0 { };
struct C2 { char p; C0 m; };
struct D0 { char p; ~D0 () = delete; };
struct D1 { D0 m; };
struct X0 { char p; X0 (const X0 &) = delete; };
struct X1 { X0 m[2]; };
struct M0 { char p; M0 (M0 &&) = default; };
struct V0 { char p; V0 (const V0 &) = default; V0 (V0 &&) = delete; };
// The first member deletes the copy constructor, the second the move
// constructor.
struct Y { V0 v; M0 m; };
struct R { char p; int &&r; R &operator= (const R &); };
// The move assignment deletes the copy constructor of A0, and the implicit one
// of P0 does not take a volatile object.
struct A0 { char p; A0 &operator= (A0 &&) = default; };
struct A1 { const A0 m; };
struct P0 { char p; };
struct P1 { volatile P0 m; };
struct P2 { const P0 m; };

struct M1 { M0 m; };
struct V1 { V0 m; };
struct N0 { char p; N0 (const N0 &) = delete; N0 (N0 &&) = default; };
struct N1 : N0 { };
struct N2 { N0 m; };
struct Base { char p; Base (const Base &); Base (Base &&) = default; };
struct Moved : Base { Moved (const Moved &) = delete; Moved (Moved &&) = default; };

static_assert (__is_trivially_copyable (C1), "C1");
static_assert (__is_trivially_copyable (M1), "M1");

void fc1 (C1) {}
void fc2 (C2) {}
void fd1 (D1) {}
void fx1 (X1) {}
void fy (Y) {}
void fr (R) {}
void fa1 (A1) {}
void fp1 (P1) {}
void fp2 (P2) {}
void fm1 (M1) {}
void fv1 (V1) {}
void fn1 (N1) {}
void fn2 (N2) {}
void fmoved (Moved) {}

extern C1 gc1 ();
extern M1 gm1 ();
C1 rc1 () { return gc1 (); }
M1 rm1 () { return gm1 (); }

// By reference: { dg-final { scan-tree-dump {void fc1 \(struct C1 & } "gimple" } }
// { dg-final { scan-tree-dump {void fc2 \(struct C2 & } "gimple" } }
// { dg-final { scan-tree-dump {void fd1 \(struct D1 & } "gimple" } }
// { dg-final { scan-tree-dump {void fx1 \(struct X1 & } "gimple" } }
// { dg-final { scan-tree-dump {void fy \(struct Y & } "gimple" } }
// { dg-final { scan-tree-dump {void fr \(struct R & } "gimple" } }
// { dg-final { scan-tree-dump {void fa1 \(struct A1 & } "gimple" } }
// { dg-final { scan-tree-dump {void fp1 \(struct P1 & } "gimple" } }
// { dg-final { scan-tree-dump {struct C1 & _[0-9]+\(D\);} "optimized" } }
// By value: { dg-final { scan-tree-dump {void fm1 \(struct M1 } "gimple" } }
// { dg-final { scan-tree-dump {void fp2 \(struct P2 } "gimple" } }
// { dg-final { scan-tree-dump {void fv1 \(struct V1 } "gimple" } }
// { dg-final { scan-tree-dump {void fn1 \(struct N1 } "gimple" } }
// { dg-final { scan-tree-dump {void fn2 \(struct N2 } "gimple" } }
// { dg-final { scan-tree-dump {void fmoved \(struct Moved } "gimple" } }
// { dg-final { scan-tree-dump-not {struct M1 & } "optimized" } }

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
