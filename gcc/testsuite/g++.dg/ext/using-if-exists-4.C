// The using_if_exists attribute where it does not belong.
// { dg-do compile { target c++11 } }
// { dg-options "" }
// { dg-additional-options "-ftrack-macro-expansion=0" }

#define UIE __attribute__((using_if_exists))

namespace NS { int i; }

using alias UIE = int;		// { dg-warning "'using_if_exists' attribute ignored" }
void f () UIE;			// { dg-warning "'using_if_exists' attribute ignored" }
int v UIE;			// { dg-warning "'using_if_exists' attribute ignored" }
struct UIE S {};		// { dg-warning "'using_if_exists' attribute ignored" }
using namespace NS UIE;		// { dg-warning "attribute directive ignored" }

struct Base {};
struct Inherit : Base
{
  using Base::Base UIE;		// { dg-warning "ignored on an inheriting constructor" }
};

template<class B>
struct DependentInherit : B
{
  using B::B UIE;		// { dg-warning "ignored on an inheriting constructor" }
};
DependentInherit<Base> dependent_inherit;

// Other attributes of a using-declaration are ignored.
using NS::i __attribute__((unused));	// { dg-warning "'unused' attribute ignored" }
using NS::x __attribute__((unused, using_if_exists)); // { dg-warning "'unused' attribute ignored" }
using NS::y [[using_if_exists]];	// { dg-warning "'using_if_exists' attribute ignored" }
// { dg-error "'y' has not been declared" "" { target *-*-* } .-1 }
using NS::z [[gnu::using_if_exists]];	// { dg-warning "'using_if_exists' attribute ignored" }
// { dg-error "'z' has not been declared" "" { target *-*-* } .-1 }
using NS::w __attribute__((using_if_exists (1))); // { dg-error "" }
