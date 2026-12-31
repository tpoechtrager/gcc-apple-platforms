// using_if_exists does not hide access and lookup errors.
// { dg-do compile { target c++11 } }

#define UIE __attribute__((using_if_exists))

class Private { int x; };	// { dg-message "declared private" }
struct Derived : Private
{
  using Private::x UIE;		// { dg-error "is private" }
};

struct A { int m; };
struct B { int m; };
struct AB : A, B {};
struct Ambiguous : AB
{
  using AB::m UIE;		// { dg-error "ambiguous" }
};

template<class T>
struct Dependent : T
{
  using T::x UIE;		// { dg-error "is private" }
  using T::m UIE;		// { dg-error "ambiguous" }
};

Dependent<Private> dependent_private;
Dependent<AB> dependent_ambiguous;
