// Test the mangling of lambdas in the initializers of variables with
// -fclang-abi-compat=4, which is that of Clang 12 and older.  The names come
// from Clang.
// { dg-do compile { target { *-*-darwin* && c++20 } } }
// { dg-options "-fclang-abi-compat=4" }

struct K { };
template <class T> inline auto id = [] (T x) { return x; };
inline auto var = [] { };
void f1 (decltype (id<int>)) { }
void f2 (decltype (var)) { }

namespace N
{
  template <class T, class U> inline auto two = [] (T, U) { };
  void f3 (decltype (two<K, K>), K) { }
}

struct S
{
  static inline auto member = [] { };
  static void f4 (decltype (member), decltype (member)) { }
};

void
use ()
{
  S::f4 (S::member, S::member);
}

// { dg-final { scan-assembler "\n__Z2f12idIiEMUliE_:" } }
// { dg-final { scan-assembler "\n__Z2f23varMUlvE_:" } }
// { dg-final { scan-assembler "\n__ZN1N2f3ENS_3twoI1KS0_EMUlS0_S0_E_ES0_:" } }
// { dg-final { scan-assembler "\n__ZN1S2f4ENS_6memberMUlvE_ES0_:" } }
