// { dg-do compile { target c++11 } }
// Members with the attribute are not part of an explicit instantiation
// definition either.  Virtual members are emitted with the vtable, and the
// explicit instantiation of a single member is not affected.

#define EXCL [[clang::exclude_from_explicit_instantiation]]

template<class T>
struct S
{
  EXCL S (int) {}
  EXCL void inclass () {}
  EXCL void outside ();
  EXCL void single () {}
  EXCL static void st () {}
  EXCL virtual void virt () {}
  void plain () {}

  EXCL static int var;
  static int plain_var;

  struct __attribute__ ((__exclude_from_explicit_instantiation__)) N
  {
    void in_n () {}
    static int var_n;
  };
};

template<class T> void S<T>::outside () {}
template<class T> int S<T>::var = 1;
template<class T> int S<T>::plain_var = 2;
template<class T> int S<T>::N::var_n = 3;

template struct S<int>;
// Also after an explicit instantiation declaration.
extern template struct S<char>;
template struct S<char>;
template void S<short>::single ();
template struct S<long>::N;

// { dg-final { scan-assembler "_ZN1SIiE5plainEv:" } }
// { dg-final { scan-assembler "_ZN1SIiE9plain_varE:" } }
// { dg-final { scan-assembler "_ZTV1SIiE:" } }
// { dg-final { scan-assembler "_ZN1SIiE4virtEv:" } }
// { dg-final { scan-assembler-not "_ZN1SIiEC\[12\]Ei" } }
// { dg-final { scan-assembler-not "_ZN1SIiE7inclassEv" } }
// { dg-final { scan-assembler-not "_ZN1SIiE7outsideEv" } }
// { dg-final { scan-assembler-not "_ZN1SIiE6singleEv" } }
// { dg-final { scan-assembler-not "_ZN1SIiE2stEv" } }
// { dg-final { scan-assembler-not "_ZN1SIiE3varE" } }
// { dg-final { scan-assembler-not "_ZN1SIiE1N" } }

// { dg-final { scan-assembler "_ZN1SIcE5plainEv:" } }
// { dg-final { scan-assembler-not "_ZN1SIcE7inclassEv" } }
// { dg-final { scan-assembler-not "_ZN1SIcE1N" } }

// { dg-final { scan-assembler "_ZN1SIsE6singleEv:" } }

// The explicit instantiation of the member class itself.
// { dg-final { scan-assembler "_ZN1SIlE1N4in_nEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE1N5var_nE:" } }
