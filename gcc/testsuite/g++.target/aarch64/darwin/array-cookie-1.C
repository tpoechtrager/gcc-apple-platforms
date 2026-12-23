// Test that new[] of a type with a destructor uses the ARM array cookie on
// arm64 Darwin: the element size and the count, 16 bytes.  Clang does this
// on every Apple arm64 target, so the arrays of one compiler can be deleted
// by the other.  The generic cookie is 8 bytes and has the count only.
// { dg-do compile { target { aarch64-*-darwin* && lp64 } } }
// { dg-options "-O2" }

typedef __SIZE_TYPE__ size_t;
void *operator new[] (size_t);
void operator delete[] (void *);

struct A { int a, b, c; ~A (); };
A *mk () { return new A[3]; }

// An over-aligned type has a cookie of its alignment, 32 bytes.  The element
// size and the count are at its start, not at its end.
struct alignas (32) C { int x; ~C (); };
C *mkc () { return new C[3]; }
C *mkcn (size_t n) { return new C[n]; }

// 3 * 12 + 16 bytes.  The element size is stored first.
// { dg-final { scan-assembler {mov\t[wx]0, 52\n} } }
// { dg-final { scan-assembler {\.quad\t12\n\t\.quad\t3\n} } }
// { dg-final { scan-assembler {\.quad\t32\n\t\.quad\t3\n} } }
// With a count that is not known, the element size 32 is stored first and the
// count second, at the start of the 32 byte cookie.
// { dg-final { scan-assembler {mov\t[wx]([0-9]+), 32\n(?:\t[^\n]*\n)?\tstp\tx\1, x[0-9]+, \[x0\]\n} } }
