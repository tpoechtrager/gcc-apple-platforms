// The availability attribute on templates: it takes effect on the
// instantiations.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-mmacosx-version-min=12.0" }

#define AV(...) __attribute__((availability (__VA_ARGS__)))
#define DEP AV (macos, introduced=10.0, deprecated=10.1, message="old")
#define UNA AV (macos, unavailable)

template <class T> DEP void fd (T) {}
template <class T> UNA void fu (T) {}
template <class T> AV (macos, introduced=10.0, obsoleted=10.1) void fo (T) {}
template <class T> AV (macos, introduced=27.0, strict) void fs (T) {}

template <class T> struct C
{
  DEP void deprecated_member () {}
  UNA void unavailable_member () {}
  DEP static int deprecated_static;
  template <class V> DEP void member_template () {}
};
template <class T> int C<T>::deprecated_static = 0;

template <class T> struct P { void a () {} };
template <> struct P<int> { UNA void a () {} };
template <class T> struct P<T *> { DEP void b () {} };

struct F { template <class T> friend DEP void fr (F, T) {} };
template <class T> using AD DEP = T;
template <class T> void spec (T) {}
template <> DEP void spec<int> (int) {}

// An attribute for the platform overrides anyAppleOS, on templates too.
template <class T>
AV (anyAppleOS, unavailable) AV (macos, introduced=10.0) void any1 (T) {}
template <class T>
AV (macos, introduced=10.0) AV (anyAppleOS, unavailable) void any2 (T) {}
template <class T> AV (anyAppleOS, unavailable) void any3 (T) {}

template <class T> DEP auto deduced (T x) -> T { return x; }

#if __cplusplus >= 201703L
template <class T> DEP constexpr T var = T ();
#endif

void
use ()
{
  fd (1);	// { dg-warning "is deprecated: old" }
  fu (1);	// { dg-error "is unavailable" }
  fo (1);	// { dg-error "is unavailable" }
  fs (1);	// { dg-error "is unavailable" }
  C<int> c;
  c.deprecated_member ();	// { dg-warning "is deprecated: old" }
  c.unavailable_member ();	// { dg-error "is unavailable" }
  C<int>::deprecated_static++;	// { dg-warning "is deprecated: old" }
  c.member_template<int> ();	// { dg-warning "is deprecated: old" }
  P<int> p1;
  p1.a ();	// { dg-error "is unavailable" }
  P<int *> p2;
  p2.b ();	// { dg-warning "is deprecated: old" }
  fr (F (), 1);	// { dg-warning "is deprecated: old" }
  AD<int> x = 0;	// { dg-warning "is deprecated: old" }
  spec (1);	// { dg-warning "is deprecated: old" }
  any1 (1);
  any2 (1);
  any3 (1);	// { dg-error "is unavailable" }
  deduced (1);	// { dg-warning "is deprecated: old" }
#if __cplusplus >= 201703L
  var<int>;	// { dg-warning "is deprecated: old" "" { target c++17 } }
#endif
}
