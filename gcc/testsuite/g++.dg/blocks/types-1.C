// Block pointer types are the same however they are written, and differ
// from pointers to functions.
// { dg-do compile }
// { dg-options "-std=c++11" }

template <class T, class U> struct same { static const bool v = false; };
template <class T> struct same<T, T> { static const bool v = true; };

typedef int F (int, char);
typedef F G;
typedef int (^B) (int, char);

F ^x = ^F { return 7; };
G ^y = x;
B z = y;

static_assert (same<F ^, int (^) (int, char)>::v, "");
static_assert (same<G ^, B>::v, "");
static_assert (same<decltype (x), B>::v, "");
static_assert (same<F ^const, const B>::v, "");
static_assert (same<F ^*, B *>::v, "");
static_assert (same<void (^) (F ^), void (^) (B)>::v, "");
static_assert (same<decltype (^(B) {}), void (^) (F ^)>::v, "");

template <class R, class A, class C> struct make { typedef R (^type) (A, C); };
static_assert (same<make<int, int, char>::type, B>::v, "");

typedef void (^VB) (void);
typedef void (*VF) (void);

static_assert (!same<VB, VF>::v, "");
static_assert (!__is_same (VB, VF), "");
static_assert (!same<VB *, VF *>::v, "");
static_assert (!same<void (^) (VB), void (^) (VF)>::v, "");
static_assert (!same<void (*) (VB), void (*) (VF)>::v, "");
static_assert (!same<B, F *>::v, "");

template <class T> struct kind { static const int v = 0; };
template <class R, class... A> struct kind<R (^) (A...)>
{ static const int v = 1; };
template <class R, class... A> struct kind<R (*) (A...)>
{ static const int v = 2; };

static_assert (kind<VB>::v == 1, "");
static_assert (kind<VF>::v == 2, "");
static_assert (kind<F ^>::v == 1, "");
static_assert (kind<F *>::v == 2, "");
static_assert (kind<decltype (x)>::v == 1, "");

char g (B);
short g (F *);
static_assert (sizeof (g (x)) == 1, "");
static_assert (sizeof (g ((F *) 0)) == 2, "");

template <class R, class A, class C> int h (R (^) (A, C)) { return 0; }
int i = h (x);
