// { dg-do compile { target c++11 } }
// Members with the attribute are not part of an explicit instantiation
// declaration.  The object that uses them defines them.

#define EXCL __attribute__ ((exclude_from_explicit_instantiation))

template<class T>
struct S
{
  S () {}
  EXCL S (int) {}
  EXCL ~S () {}

  EXCL void inclass () {}
  EXCL void early () {}
  EXCL void outside ();
  void outside_attr_on_definition ();
  EXCL void attr_on_declaration ();
  EXCL static void st () {}
  EXCL virtual void virt () {}
  void plain () {}
  void plain_outside ();

  EXCL static int var;
  static int plain_var;

  struct EXCL N
  {
    void in_n () {}
    static int var_n;
  };

  struct EXCL Fwd;

  struct M
  {
    EXCL void in_m () {}
    void plain_m () {}
  };
};

template<class T> void S<T>::outside () {}
template<class T> EXCL void S<T>::outside_attr_on_definition () {}
template<class T> void S<T>::attr_on_declaration () {}
template<class T> void S<T>::plain_outside () {}
template<class T> int S<T>::var = 1;
template<class T> int S<T>::plain_var = 2;
template<class T> int S<T>::N::var_n = 3;
template<class T> struct S<T>::Fwd { void in_fwd () {} };

// A member class of a partial specialization.
template<class T> struct P;
template<class T> struct P<T *> { struct EXCL N { void in_n () {} }; };
extern template struct P<long *>;

void
before (S<long> &s)
{
  s.early ();
}

extern template struct S<long>;

void
use (S<long> &s, S<long>::N &n, S<long>::Fwd &f, S<long>::M &m, P<long *>::N &pn)
{
  pn.in_n ();
  S<long> t;
  S<long> u (1);
  s.inclass ();
  s.outside ();
  s.outside_attr_on_definition ();
  s.attr_on_declaration ();
  s.st ();
  s.S<long>::virt ();
  s.plain ();
  s.plain_outside ();
  s.var = s.plain_var;
  n.in_n ();
  n.var_n = 0;
  f.in_fwd ();
  m.in_m ();
  m.plain_m ();
}

// { dg-final { scan-assembler "_ZN1SIlEC\[12\]Ei:" } }
// { dg-final { scan-assembler "_ZN1SIlED\[12\]Ev:" } }
// { dg-final { scan-assembler "_ZN1SIlE7inclassEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE5earlyEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE7outsideEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE26outside_attr_on_definitionEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE19attr_on_declarationEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE2stEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE4virtEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE3varE:" } }
// { dg-final { scan-assembler "_ZN1SIlE1N4in_nEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE1N5var_nE:" } }
// { dg-final { scan-assembler "_ZN1SIlE3Fwd6in_fwdEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE1M4in_mEv:" } }
// { dg-final { scan-assembler "_ZN1PIPlE1N4in_nEv:" } }

// The other members are used, but not defined here.
// { dg-final { scan-assembler "_ZN1SIlEC1Ev" } }
// { dg-final { scan-assembler-not "_ZN1SIlEC\[12\]Ev:" } }
// { dg-final { scan-assembler "_ZN1SIlE5plainEv" } }
// { dg-final { scan-assembler-not "_ZN1SIlE5plainEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE13plain_outsideEv" } }
// { dg-final { scan-assembler-not "_ZN1SIlE13plain_outsideEv:" } }
// { dg-final { scan-assembler "_ZN1SIlE9plain_varE" } }
// { dg-final { scan-assembler-not "_ZN1SIlE9plain_varE:" } }
// { dg-final { scan-assembler "_ZN1SIlE1M7plain_mEv" } }
// { dg-final { scan-assembler-not "_ZN1SIlE1M7plain_mEv:" } }
