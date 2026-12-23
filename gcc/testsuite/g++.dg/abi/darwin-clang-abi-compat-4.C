// Test the mangling of constrained templates and auto template parameters with
// -fclang-abi-compat=4, which is that of Clang 17 and older.  The names come
// from Clang.
// { dg-do compile { target { *-*-darwin* && c++20 } } }
// { dg-options "-fclang-abi-compat=4" }

template <class T> concept Small = sizeof (T) <= 8;
template <Small T> T twice (T t) { return t; }
template <auto N> int number () { return N; }
template <class T> requires Small<T> int req (T) { return 0; }
template <class T> int req2 (T) requires Small<T> { return 0; }
int number2 (Small auto x) { return 0; }
template <Small auto N> int n3 () { return 1; }
template <class T, T N> int n4 () { return 1; }
template <class T> struct Fr
{
  friend void fr2 (Fr) requires (sizeof (T) > 0) { }
};
template <class T, bool B> struct X { };
template <class T> void cid (X<T, Small<T>>) { }

void
use ()
{
  twice (21);
  number<42> ();
  req (1);
  req2 (1);
  number2 (1);
  n3<1> ();
  n4<int, 3> ();
  cid<int> (X<int, true> ());
  fr2 (Fr<int> ());
}

// { dg-final { scan-assembler "\n__Z5twiceIiET_S0_:" } }
// { dg-final { scan-assembler "\n__Z6numberILi42EEiv:" } }
// { dg-final { scan-assembler "\n__Z3reqIiEiT_:" } }
// { dg-final { scan-assembler "\n__Z4req2IiEiT_:" } }
// { dg-final { scan-assembler "\n__Z7number2IiEiT_:" } }
// { dg-final { scan-assembler "\n__Z2n3ILi1EEiv:" } }
// { dg-final { scan-assembler "\n__Z2n4IiLi3EEiv:" } }
// { dg-final { scan-assembler "\n__Z3cidIiEv1XIT_XL_Z5SmallIS1_EEEE:" } }
// { dg-final { scan-assembler "\n__Z3fr22FrIiE:" } }
