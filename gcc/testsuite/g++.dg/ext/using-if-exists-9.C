// A name that using_if_exists does not find hides the declarations of
// enclosing scopes, as in Clang.
// { dg-do compile { target c++11 } }

#define UIE __attribute__((using_if_exists))

int f (int);
int x, y;
struct type {};
struct S {};
void adl (S);
namespace NS {}

struct B {};
struct D : B
{
  using B::f UIE;		// { dg-message "using-declaration declared here" }
  using B::type UIE;
  using B::adl UIE;
  void g () { f (1); }		// { dg-error "'f' was not declared" }
  void h () { type t; }		// { dg-error "'type' was not declared" }
  void i () { adl (S ()); }	// { dg-error "'adl' was not declared" }
};

struct Derived : D
{
  void g () { f (1); }		// { dg-error "'f' was not declared" }
};

void
member_access (D d)
{
  d.f (1);			// { dg-error "no member named 'f'" }
  D::f (1);			// { dg-error "'f' is not a member of 'D'" }
}

// An own member replaces the placeholder.
struct Own : B
{
  using B::f UIE;
  int f (int);
  using B::x UIE;
  int x;
  int g () { return f (x); }
};

// A declaration of a base replaces none, the placeholder hides it.
struct Base { void f (); };
struct Hides : Base
{
  using Base::nope UIE;
  void g () { f (); }
};

void
block ()
{
  using NS::x UIE;		// { dg-message "using-declaration declared here" }
  using NS::type UIE;
  using NS::adl UIE;
  x = 1;			// { dg-error "'x' was not declared" }
  adl (S ());			// { dg-error "'adl' was not declared" }
  {
    int x = 0;			// An inner declaration hides the placeholder.
    x = 1;
  }
}

void
block_type ()
{
  using NS::type UIE;
  type t;			// { dg-error "'type' was not declared" }
}

template<class T>
void
in_template (T t)
{
  using NS::y UIE;
  using NS::adl UIE;
  y = 1;			// { dg-error "'y' was not declared" }
  adl (t);			// { dg-error "'adl' was not declared" }
}

// A nested namespace.
namespace N
{
  using NS::x UIE;
  using NS::adl UIE;
  int *p = &x;			// { dg-error "'x' was not declared" }
  void g () { adl (S ()); }	// { dg-error "'adl' was not declared" }
  namespace Inner { int *q = &x; } // { dg-error "'x' was not declared" }
}
int *nx = &N::x;		// { dg-error "'x' is not a member of 'N'" }

// A using-directive does not add the placeholder to a declaration.
int only_global;
namespace Nominated { using NS::only_global UIE; }
namespace User
{
  using namespace Nominated;
  int *p = &only_global;
}

// A later declaration replaces the placeholder.
namespace Later
{
  using NS::v UIE;
  int v;
  using NS::fn UIE;
  void fn (int);
  using NS::cls UIE;
  struct cls {};
  void g () { fn (v); cls c; }
  using NS::w UIE;
}
namespace NS2 { int w; }
namespace Later { using NS2::w; int g2 () { return w; } }

// A using-declaration of a placeholder.
namespace Std { using ::nothing UIE; }
using Std::nothing UIE;
namespace Wrapper
{
  using Std::nothing UIE;
  int *p = &nothing;		// { dg-error "'nothing' was not declared" }
}

// SFINAE and requirements.
template<class T> auto has_member (int) -> decltype (T ().f (1), 1) { return 1; }
template<class T> int has_member (long) { return 0; }
int sfinae2 = has_member<D> (0);
#if __cpp_concepts
template<class T> concept HasF = requires (T t) { t.f (1); };
template<class T> concept HasQualified = requires { T::f (1); };
static_assert (!HasF<D> && !HasQualified<D>, "");
#endif

// Instantiation of a dependent using-declaration.
template<class T>
struct Dep : T
{
  using T::f UIE;
  void g () { f (1); }		// { dg-error "no member named 'f'" }
};
template struct Dep<B>;

template<class T>
struct DepDerived : Dep<T>
{
};
template<class T>
void
use_dep ()
{
  DepDerived<T> d;
  d.f (1);			// { dg-error "no member named 'f'" }
}
template void use_dep<B> ();
