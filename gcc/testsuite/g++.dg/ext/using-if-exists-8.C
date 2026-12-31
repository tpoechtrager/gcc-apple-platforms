// A dependent using-declaration with using_if_exists in block scope.
// { dg-do compile { target c++20 } }

#define UIE __attribute__((using_if_exists))

enum class E { a };
enum class F { b };

template<class T>
int
f ()
{
  using T::a UIE;
  return 0;
}

int found = f<E> ();
int missing = f<F> ();

template<class T>
int
g ()
{
  using T::a UIE;
  return int (a);		// { dg-error "'a' was not declared" }
}

int use_found = g<E> ();
int use_missing = g<F> ();

// An enumerator that is not found.
using E::nope UIE;
