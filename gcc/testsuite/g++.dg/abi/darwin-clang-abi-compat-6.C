// Test the mangling of -fclang-abi-compat=4 for __alignof__, an array that
// decays to a pointer (Clang 11 and older) and a dependent name (Clang 14 and
// older).  The names come from Clang.
// { dg-do compile { target { *-*-darwin* && c++20 } } }
// { dg-options "-fclang-abi-compat=4 -Wno-pedantic" }

template <class T, int N> struct W { };
template <class T> void al (W<T, __alignof__ (T)>) { }
int arr[4];
template <int *P> void ap () { }
struct DT { struct A { typedef int B; }; };
template <class T> void dn (typename T::A::B, typename T::A::B) { }

void
use ()
{
  al<int> (W<int, 4> ());
  ap<arr> ();
  ap<&arr[1]> ();
  dn<DT> (1, 2);
}

// { dg-final { scan-assembler "\n__Z2alIiEv1WIT_XatS1_EE:" } }
// { dg-final { scan-assembler "\n__Z2apIXadL_Z3arrEEEvv:" } }
// { dg-final { scan-assembler "\n__Z2apIXadsoiL_Z3arrE4EEEvv:" } }
// { dg-final { scan-assembler "\n__Z2dnI2DTEvNT_1A1BES2_:" } }
