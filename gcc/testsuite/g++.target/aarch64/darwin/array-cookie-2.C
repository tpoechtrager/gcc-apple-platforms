// Test the ARM array cookie on arm64_32 Darwin.  size_t has 32 bits, so the
// cookie of the element size and the count is 8 bytes, where the generic
// cookie has 4 bytes.  Clang does the same.
// { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O2" }

typedef __SIZE_TYPE__ size_t;
void *operator new[] (size_t);
void operator delete[] (void *);

struct A { int a, b, c; ~A (); };
A *mk () { return new A[3]; }

// A type that needs 16 bytes of alignment has a cookie of 16 bytes.  The
// element size and the count are at its start, not at its end.
struct alignas (16) D { int x; ~D (); };
D *mkd (int n) { return new D[n]; }

D *mkd3 () { return new D[3]; }

// 3 * 12 + 8 bytes.  The cookie holds the element size first and the count
// second, as two 32-bit words.
// { dg-final { scan-assembler {mov\tw0, 44\n} } }
// { dg-final { scan-assembler {\.long\t12\n\t\.long\t3\n} } }
// 3 * 16 + 16 bytes: element size 16 first, then the count 3.
// { dg-final { scan-assembler {\.long\t16\n\t\.long\t3\n} } }
// A count that is not known: the element size is stored from a register that
// holds 16, then the count.
// { dg-final { scan-assembler {mov\t(w[0-9]+), 16\n\tstp\t\1, w[0-9]+, \[x0\]\n} } }
