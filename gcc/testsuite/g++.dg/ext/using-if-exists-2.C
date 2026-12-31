// The using_if_exists attribute in class scope and in templates.
// { dg-do compile { target c++11 } }
// { dg-options "-Wno-c++17-extensions" }

#define UIE __attribute__((using_if_exists))

struct Empty {};
struct Full
{
  void mf ();
  static int si;
  typedef int mt;
};

struct NonDependent : Full
{
  using Full::mf UIE;
  using Full::nope UIE;
  UIE using Full::nope2;
  [[clang::using_if_exists]] using Full::nope3;
  using Full::si UIE, Full::nope4 UIE;
  void g () { mf (); si = 0; }
};

void
use_nondependent (NonDependent n)
{
  n.mf ();
  n.nope ();			// { dg-error "no member named 'nope'" }
}

struct NotABase {};
struct Wrong
{
  using NotABase::x UIE;	// { dg-error "not a base" }
};

namespace NS {}
struct FromNamespace
{
  using NS::x UIE;		// { dg-error "non-member" }
};

template<class B>
struct Dependent : B
{
  using B::mf UIE;
  using B::si UIE;
  using typename B::mt UIE;
};

// Several instantiations, with and without the names.
Dependent<Empty> empty;
Dependent<Full> full;
Dependent<Full>::mt full_mt;

void
use_dependent ()
{
  full.mf ();
  full.si = 0;
  (&full)->mf ();
  empty.mf ();			// { dg-error "no member named 'mf'" }
  empty.si = 0;			// { dg-error "no member named 'si'" }
  Dependent<Empty>::mt y;	// { dg-error "'mt'" }
}

// SFINAE.
template<class T> decltype (T ().mf (), 1) has_mf (int) { return 1; }
template<class T> int has_mf (long) { return 0; }
template<class T, class = typename T::mt> int has_mt (int) { return 1; }
template<class T> int has_mt (long) { return 0; }

#if __cpp_concepts
template<class T> concept HasMf = requires (T t) { t.mf (); };
template<class T> concept HasMt = requires { typename T::mt; };
static_assert (HasMf<Dependent<Full>> && !HasMf<Dependent<Empty>>, "");
static_assert (HasMt<Dependent<Full>> && !HasMt<Dependent<Empty>>, "");
#endif

int sfinae = has_mf<Dependent<Empty>> (0) + has_mt<Dependent<Empty>> (0);

// Uses inside the template are diagnosed at instantiation.
template<class B>
struct Uses : B
{
  using B::mf UIE;
  using B::si UIE;
  using typename B::mt UIE;

  void call () { mf (); }	// { dg-error "no member named 'mf'" }
  void read () { si = 0; }	// { dg-error "'si'" }
  void type () { mt x = 0; }	// { dg-error "'mt'" }
};

template struct Uses<Full>;
template struct Uses<Empty>;

// A declaration of an enclosing scope does not stand in for a missing member.
int hidden (int);
int hidden_var;
typedef int hidden_type;
namespace N { struct X {}; int hidden (X); }
struct WithHidden
{
  int hidden (int);
  int hidden (N::X);
  static int hidden_var;
  typedef int hidden_type;
};

template<class B>
struct Hides : B
{
  using B::hidden UIE;
  using B::hidden_var UIE;
  using typename B::hidden_type UIE;

  void call () { hidden (0); }	// { dg-error "no member named 'hidden'" }
  void adl () { hidden (N::X ()); } // { dg-error "no member named 'hidden'" }
  void read () { hidden_var = 0; } // { dg-error "no member named 'hidden_var'" }
  void type () { hidden_type x = 0; } // { dg-error "no type named 'hidden_type'" }
  int size () { return sizeof (hidden (0)); } // { dg-error "no member named 'hidden'" }
};

template struct Hides<WithHidden>;
template struct Hides<Empty>;

// The attribute survives the instantiation of an enclosing template.
template<class T>
struct Enclosing
{
  template<class B>
  struct Nested : B, T
  {
    using B::mf UIE;
    UIE using B::nope;
  };
};

Enclosing<NotABase>::Nested<Empty> nested;

// A name of a non-dependent base in a template.
template<class>
struct NonDependentInTemplate : Full
{
  using Full::mf UIE;
  using Full::nope UIE;
};

NonDependentInTemplate<int> non_dependent_in_template;

template<class T>
void
local_class (T)
{
  struct Local : T
  {
    using T::mf UIE;
  } l;
}

template void local_class (Empty);
