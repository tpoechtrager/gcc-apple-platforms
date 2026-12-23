// Test that the packed attribute also applies to a member of non-POD type, as in
// Clang for Darwin, and that a reference can be bound to such a member.
// { dg-do compile { target { { *-apple-* && { ! powerpc*-*-* } } && c++11 } } }
// { dg-options "-Wno-invalid-offsetof -Wno-address-of-packed-member" }

struct Base { int i; };
struct Derived : Base { };
struct __attribute__ ((packed)) P { char c; Derived d; };	// { dg-bogus "ignoring packed" }
static_assert (sizeof (P) == 5 && alignof (P) == 1, "P");
static_assert (__builtin_offsetof (P, d) == 1, "P::d");

struct NonTrivial
{
  NonTrivial ();
  NonTrivial (const NonTrivial &);
  ~NonTrivial ();
  void f ();
  int i;
};
struct __attribute__ ((packed)) Q
{
  char c;
  NonTrivial n;
  short s;
  NonTrivial a[2];
};
static_assert (sizeof (Q) == 15 && alignof (Q) == 1, "Q");
static_assert (__builtin_offsetof (Q, s) == 5, "Q::s");
static_assert (__builtin_offsetof (Q, a) == 7, "Q::a");

struct Virtual { virtual void f (); };
struct __attribute__ ((packed)) R { char c; Virtual v; };
static_assert (sizeof (R) == 1 + sizeof (void *), "R");

template <typename T> struct __attribute__ ((packed)) T1 { char c; T t; };
static_assert (sizeof (T1<NonTrivial>) == 5, "T1");

void f (NonTrivial &);
void g (const NonTrivial &);

Q
h (Q &q)
{
  q.n.f ();
  f (q.n);
  g (q.n);
  return q;
}
