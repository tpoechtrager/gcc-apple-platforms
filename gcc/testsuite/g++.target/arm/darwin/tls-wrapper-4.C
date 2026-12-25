// Test the init functions and wrappers of the comdat thread_local variables
// as Clang defines them.  There is no exported init function _ZTH, the
// wrapper of an inline variable calls the init function of this file, which
// is local.  An explicit instantiation of a variable template or of a static
// data member of a class template defines the wrapper, which is not called
// in this file, also if the variable needs no dynamic initialization.  An
// explicit instantiation declaration calls the wrapper that another file
// defines and does not define it.
// { dg-do compile { target { { ! armv7k-*-darwin* } && c++17 } } }
// { dg-options "-O0 -mthumb -march=armv7-a -mios-version-min=9.0" }

struct S { S (); ~S (); int x; };
inline thread_local S in;
template <class T> thread_local S tv;
template thread_local S tv<int>;
template <class T> thread_local int tc = 5;
template thread_local int tc<char>;
template <class T> struct A { static thread_local int m; };
template <class T> thread_local int A<T>::m = 7;
template struct A<short>;
template <class T> thread_local S ex;
extern template thread_local S ex<int>;

int
f ()
{
  return in.x + ex<int>.x;
}

// { dg-final { scan-assembler-not {__ZTH} } }
// { dg-final { scan-assembler {\.weak_definition __ZTW2in\n} } }
// { dg-final { scan-assembler {\.private_extern __ZTW2in\n} } }
// { dg-final { scan-assembler {\.weak_definition __ZTW2tvIiE\n} } }
// { dg-final { scan-assembler {\.weak_definition __ZTW2tcIcE\n} } }
// { dg-final { scan-assembler {\.weak_definition __ZTWN1AIsE1mE\n} } }
// { dg-final { scan-assembler-not {__ZTW2exIiE:} } }
// { dg-final { scan-assembler {bl\t__ZTW2exIiE\n} } }
