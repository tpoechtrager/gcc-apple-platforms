// Test that a class is not a POD on Darwin if a member of a union in it has a
// nontrivial default constructor or destructor, in all language modes.  The
// values are those of Clang 23.
// { dg-do compile { target { *-apple-* && c++11 } } }
// { dg-options "" }

struct D { D (); int a; char b; };
struct E { ~E (); int a; char b; };
struct N { N (int); int a; char b; };
struct P { int a; char b; };

template <class T> struct Anon { union { T t; int i; }; char c; };
template <class T> union U { T t; int i; };
template <class T> struct Named { U<T> u; char c; };
template <class T> struct Array { U<T> u[1]; char c; };
template <class T> struct Derived : Named<T> {};
template <class T> struct Nested { union { struct { T t; }; int i; }; char c; };
template <class T> struct Init { union { T t; int i = 1; }; char c; };
template <class T> struct X : T { char d; };

// X<T>::d is in the tail padding of T if T is not a POD.
template <class T, bool POD> struct Check
{
  static_assert (sizeof (T) == 12, "size");
  static_assert (sizeof (X<T>) == (POD ? 16 : 12), "tail padding");
};

template <class T, bool POD> struct CheckAll
{
  Check<Anon<T>, POD> a;
  Check<Named<T>, POD> b;
  Check<Array<T>, POD> c;
  Check<Derived<T>, POD> d;
  Check<Nested<T>, POD> e;
};

template struct CheckAll<D, false>;
template struct CheckAll<E, false>;
template struct CheckAll<N, false>;
template struct CheckAll<P, true>;
template struct Check<Init<D>, false>;
template struct Check<Init<P>, false>;
