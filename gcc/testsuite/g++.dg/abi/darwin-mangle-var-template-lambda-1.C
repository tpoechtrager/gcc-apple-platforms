// A lambda in the initializer of a variable template is in a
// <data-member-prefix>.
// { dg-do compile { target { *-*-darwin* && c++20 } } }

template <class T> auto tg = [] (int x) { return x + 1; };

template <class T> struct S
{
  static inline auto x = [] { return 1; };
  template <class U> static inline auto y = [] (U) { return 2; };
};

template <class T> auto two = [] (T *) { return 3; };

int
f (int v)
{
  return (tg<int> (v) + S<int>::x () + S<int>::y<char> ('a')
	  + two<int> (nullptr));
}

// { dg-final { scan-assembler "__ZNK2tgIiEMUliE_clEi:" } }
// { dg-final { scan-assembler "__ZNK1SIiE1xMUlvE_clEv:" } }
// { dg-final { scan-assembler "__ZNK1SIiE1yIcEMUlcE_clEc:" } }
