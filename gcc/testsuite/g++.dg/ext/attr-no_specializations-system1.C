// A system header may specialize its own no_specializations templates,
// as libc++ does.  User code may not, also not through a macro.
// { dg-do compile { target c++14 } }

#include "attr-no_specializations-system.h"

A<int *> a;
static_assert (v<int *>, "");

template <> struct A<int> {};		// { dg-error "cannot be specialized" }
template <class T> struct A<T &> {};	// { dg-error "cannot be specialized" }
template <> constexpr bool v<int> = true; // { dg-error "cannot be specialized" }
template <> void f<int> (int) {}	// { dg-error "cannot be specialized" }
SPEC (long);				// { dg-error "cannot be specialized" }
SPECV (long);				// { dg-error "cannot be specialized" }
template <> struct A<float> BODY;	// { dg-error "cannot be specialized" }
#define USER template <> struct A<double> {} // { dg-error "cannot be specialized" }
USER;
