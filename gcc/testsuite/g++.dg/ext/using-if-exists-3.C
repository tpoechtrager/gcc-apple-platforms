// The using_if_exists attribute on a pack expansion.
// { dg-do compile { target c++17 } }

#define UIE __attribute__((using_if_exists))

struct A { void f (int); using t = int; };
struct B { void f (char *); };
struct C {};
struct D {};

template<class... Ts>
struct Pack : Ts...
{
  using Ts::f... UIE;
};

template<class... Ts>
struct Prefix : Ts...
{
  UIE using Ts::f...;
};

template<class... Ts>
struct Types : Ts...
{
  using typename Ts::t... UIE;
};

void
use (Pack<A, B, C> some, Pack<C, A> one, Pack<C, D> none, Pack<> empty,
     Prefix<C, A, B> prefix)
{
  some.f (1);
  some.f ((char *) 0);
  one.f (1);
  none.f (1);			// { dg-error "no member named 'f'" }
  empty.f (1);			// { dg-error "no member named 'f'" }
  prefix.f (1);
  prefix.f ((char *) 0);
}

Types<C, A>::t one_type;
Types<C, D>::t no_type;		// { dg-error "'t'" }

// Only some bases have the name, and an outer scope has it too.
void f (int);

template<class... Ts>
struct Outer : Ts...
{
  using Ts::f... UIE;
  void g () { f (1); }
};

template struct Outer<C, A>;
