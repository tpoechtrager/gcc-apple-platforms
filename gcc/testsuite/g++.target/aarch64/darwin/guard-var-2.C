// Test the size of guard variables on arm64 Darwin: 8 bytes, as with Clang.
// { dg-do compile { target { aarch64-*-darwin* && lp64 } } }
// { dg-options "-O2" }

int f ();
int g () { static int x = f (); return x; }

template <class T> struct S { static int v; };
template <class T> int S<T>::v = f ();
int h () { return S<int>::v; }

// { dg-final { scan-assembler {\.zerofill __DATA,__bss,__ZGVZ1gvE1x,8,3\n} } }
// { dg-final { scan-assembler {__ZGVN1SIiE1vE:\n\t\.space 8\n} } }
