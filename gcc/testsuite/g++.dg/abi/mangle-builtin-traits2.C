// Traits that Clang lacks or does not mangle stay an error in signatures.
// { dg-do compile { target c++20 } }

template<bool> struct B {};

template<class T> void f (B<__array_rank (T) == 0>) {}	// { dg-error "built-in trait" }
template<class T>
void g (B<__is_invocable (T)>) {}	// { dg-error "built-in trait" }

void
h ()
{
  f<int> ({});
  g<int> ({});
}
