// The using_if_exists attribute in namespace and block scope.
// { dg-do compile { target c++11 } }
// { dg-options "-Wno-c++17-extensions" }

#define UIE __attribute__((using_if_exists))

namespace NS { int i; void f (); struct S {}; }

// A name that is found is declared as usual.
using NS::i UIE;
using NS::f __attribute__((__using_if_exists__));
using NS::S UIE;
int found () { f (); S s; return i; }

// A name that is not found is no error, also when declared twice.
using NS::a UIE;
using NS::a UIE;
using ::b UIE;
namespace std { using ::c UIE; }

int use_a = a;			// { dg-error "'a' was not declared" }
int use_b = ::b;		// { dg-error "'::b' has not been declared" }
int use_c = std::c;		// { dg-error "'c' is not a member of 'std'" }
a *use_type;			// { dg-error "does not name a type" }

// The scope has to exist.
using NotNS::x UIE;		// { dg-error "'NotNS' has not been declared" }
using NS::NotNS::x UIE;		// { dg-error "'NS::NotNS' has not been declared" }

// Other errors stay.
namespace Outer { namespace Inner {} }
using Outer::Inner UIE;		// { dg-error "may not name namespace" }

namespace A { int amb; }
namespace B { int amb; }
namespace C { using namespace A; using namespace B; }
using C::amb UIE;		// { dg-error "ambiguous" }

// Without the attribute the name has to exist.
using NS::a;			// { dg-error "'a' has not been declared" }

// Before `using'.
UIE using NS::p1;
[[clang::using_if_exists]] using NS::p2;
[[_Clang::__using_if_exists__]] using NS::p3;
__attribute__((__using_if_exists__)) using NS::p4, NS::p5;
[[clang::using_if_exists]] using NS::i;

// After the declarator.
using NS::s1 [[clang::using_if_exists]];
using NS::s2 [[_Clang::__using_if_exists__]];
using NS::s3 UIE, NS::i UIE, NS::s4 UIE;
using NS::s5 UIE, NS::s6;	// { dg-error "'s6' has not been declared" }

// It applies to the declarator it follows only.
using NS::s7, NS::s8 UIE;	// { dg-error "'s7' has not been declared" }

extern "C++" UIE using NS::l1;

void
block ()
{
  using NS::x UIE;
  UIE using NS::y;
  [[clang::using_if_exists]] using NS::z, NS::i;
  __extension__ UIE using NS::w;
  i = 1;
  x = 1;			// { dg-error "'x' was not declared" }
}

template<class T>
void
block_in_template (T)
{
  using NS::x UIE;
  UIE using NS::y;
  using NS::i UIE;
  i = 1;
}

template void block_in_template (int);
