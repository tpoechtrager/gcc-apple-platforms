// Test the size of guard variables on arm64_32 Darwin.  Clang uses a guard
// of the size of size_t on Apple ARM targets, so a guard has 4 bytes here.
// GCC and Clang share the guard of a template static data member, which is
// a weak definition, so a larger guard would overwrite the next variable.
// { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O2" }

int f ();
int g () { static int x = f (); return x; }

template <class T> struct S { static int v; };
template <class T> int S<T>::v = f ();
int h () { return S<int>::v; }

// { dg-final { scan-assembler {\.zerofill __DATA,__bss,__ZGVZ1gvE1x,4,2\n} } }
// { dg-final { scan-assembler {__ZGVN1SIiE1vE:\n\t\.space 4\n} } }
