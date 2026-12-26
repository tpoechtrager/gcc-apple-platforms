// Test that delete[] of a type with a destructor reads the count from the ARM
// array cookie on arm64_32 Darwin: the count is at offset 4 of the cookie, the
// element size at offset 0.  The cookie is 8 bytes, or 16 or 32 bytes for a
// type with alignas (16) or alignas (32).  Clang does the same.
// { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O2" }

typedef __SIZE_TYPE__ size_t;
void *operator new[] (size_t);
void operator delete[] (void *);

struct A { int a, b, c; ~A (); };
void dela (A *p) { delete[] p; }

struct alignas (16) D { int x; ~D (); };
void deld (D *p) { delete[] p; }

struct alignas (32) C { int x; ~C (); };
void delc (C *p) { delete[] p; }

// Each function loads the count from the pointer minus (cookie - 4).
// { dg-final { scan-assembler {__Z4delaP1A:(.*\n)+?\tldr\tw[0-9]+, \[x[0-9]+, -4\]\n} } }
// { dg-final { scan-assembler {__Z4deldP1D:(.*\n)+?\tldr\tw[0-9]+, \[x[0-9]+, -12\]\n} } }
// { dg-final { scan-assembler {__Z4delcP1C:(.*\n)+?\tldr\tw[0-9]+, \[x[0-9]+, -28\]\n} } }
// The memory is freed from the start of the cookie.
// { dg-final { scan-assembler {sub\tw0, w[0-9]+, #8\n} } }
// { dg-final { scan-assembler {sub\tw0, w[0-9]+, #16\n} } }
// { dg-final { scan-assembler {sub\tw0, w[0-9]+, #32\n} } }
