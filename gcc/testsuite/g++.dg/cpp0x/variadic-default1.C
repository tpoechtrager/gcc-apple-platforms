// Core DR 115: explicit arguments and default arguments identify a single
// specialization, also with a default argument after a parameter pack.
// { dg-do compile { target c++11 } }

template<class T, class U> struct same { static constexpr bool v = false; };
template<class T> struct same<T, T> { static constexpr bool v = true; };

template<class T, int N> struct R {};
struct L {};
struct F { template<class U> F (U); };
template<class U> void h (U);

template<class T, class... A, int = 0> T *f (A &&...);

F g1 = f<L>;
auto g2 = f<L>;
auto &g3 = *f<L>;
decltype (f<L>) *g4;
static_assert (same<decltype (g2), L *(*) ()>::v, "");

template<class T, class... A, class = int> T *f2 (A &&...);

F g5 = f2<L>;
auto g6 = f2<L>;
auto &g7 = *f2<L>;
decltype (f2<L>) *g8;

void
calls ()
{
  h (f<L>);
  h (f2<L>);
  // Deduction of the pack in a call is unchanged.
  f<L> (1, 2);
  f2<L> ();
}

// The template-id is the first and only use in a template.
template<class T>
void
in_template ()
{
  auto p = f<T>;
  p ();
}
template void in_template<L> ();

struct M
{
  template<class T, class... A, int = 0> static void f (A &&...) {}
};
auto m1 = M::f<L>;
auto m2 = &M::f<L>;

// SFINAE in the default argument leaves one overload.
template<bool, class = void> struct enable_if {};
template<class T> struct enable_if<true, T> { using type = T; };

template<class T, class... A,
	 typename enable_if<sizeof (T) == 1, int>::type = 0>
R<T, 1> o (A &&...);
template<class T, class... A,
	 typename enable_if<sizeof (T) != 1, int>::type = 0>
R<T, 2> o (A &&...);

struct Big { char c[4]; };
auto o1 = o<char>;
auto o2 = o<Big>;
F o3 = o<Big>;
static_assert (same<decltype (o1 ()), R<char, 1> >::v, "");
static_assert (same<decltype (o2 ()), R<Big, 2> >::v, "");

// Default arguments that depend on earlier parameters.
template<class T, class... A, class U = T *> U d1 (A &&...);
template<class T, class... A, class U = decltype (T (), char ())> U d2 (A &&...);
template<class... A, int N = sizeof... (A)> R<void, N> d3 (A &&...);
template<class... A, class U = R<void, sizeof... (A)> > U d4 (A &&...);

auto p1 = d1<int>;
auto p2 = d2<int>;
auto p3 = d3<>;
auto p4 = d3<int, char>;
auto p5 = d4<>;
static_assert (same<decltype (p1 ()), int *>::v, "");
static_assert (same<decltype (p2 ()), char>::v, "");
static_assert (same<decltype (p3 ()), R<void, 0> >::v, "");
static_assert (same<decltype (p4 (1, 'a')), R<void, 2> >::v, "");
static_assert (same<decltype (p5 ()), R<void, 0> >::v, "");

// More than one pack before the default argument.
template<class... A, class... B, int I = 7> R<void, I> two (A..., B...);

auto t1 = two<>;
auto t2 = two<int, int>;
static_assert (same<decltype (t1 ()), R<void, 7> >::v, "");
static_assert (same<decltype (t2 (1, 2)), R<void, 7> >::v, "");

// Fixed parameter packs.
template<class... T>
struct S
{
  template<T... V, int I = 7> struct one { static constexpr int i = I; };
  template<T... V, T... W, int I = 7> struct two { static constexpr int i = I; };
};

static_assert (S<>::one<>::i == 7, "");
static_assert (S<int, int>::one<1, 2>::i == 7, "");
static_assert (S<int, int>::one<1, 2, 3>::i == 3, "");
static_assert (S<>::two<>::i == 7, "");
static_assert (S<int, int>::two<1, 2, 3, 4>::i == 7, "");
static_assert (S<int, int>::two<1, 2, 3, 4, 5>::i == 5, "");

S<int, int>::one<> e1; // { dg-error "wrong number of template arguments .0, should be 2" }

// A parameter without a default argument after the pack still needs one.
template<class... A, class T> void miss ();
template<class... A, int = 0, class T> void miss2 ();

auto e3 = miss<>; // { dg-error "unable to deduce" }
auto e4 = miss<int>; // { dg-error "unable to deduce" }
auto e5 = miss2<>; // { dg-error "unable to deduce" }

void
missing ()
{
  miss<> (); // { dg-error "no matching function" }
}

template<class U> char sfinae (int, decltype (F (miss<U>)) * = nullptr);
template<class U> long sfinae (long);
static_assert (sizeof (sfinae<int> (0)) == sizeof (long), "");

#if __cpp_concepts
template<class T> concept has_f = requires { F (f<T>); };
template<class T> concept has_miss = requires { F (miss<T>); };
static_assert (has_f<L>);
static_assert (!has_miss<L>);
#endif
