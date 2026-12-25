// Pointers to member functions, which are not pointer types, in a program with
// blocks enabled.
// { dg-do compile { target c++11 } }

struct S { void fn (); int m; };
typedef void (S::*T) ();

template <T P> struct N { static const bool v = P != T (); };
static_assert (N<&S::fn>::v, "");

bool f (T a, T b) { return a == b; }
bool g (T a) { return a != nullptr; }
T h (bool c, T a) { return c ? a : nullptr; }
bool i (int S::*a, int S::*b) { return a == b; }
