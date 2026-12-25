// Weak imports from templates that are newer than the deployment target.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-O2 -mmacosx-version-min=12.0" }

#define NEW __attribute__((availability (macos, introduced=27.0)))

template <class T> NEW void declared (T);
template <class T> NEW void defined (T) {}
template <class T> struct C
{
  NEW void declared_member ();
  template <class V> NEW void member_template ();
  NEW void in_class () {}
};
template <class T> NEW void external (T);
extern template void external<int> (int);
template <class T> NEW void instantiated (T) {}
template void instantiated<int> (int);
template <class T> NEW void specialized (T);
template <> NEW void specialized<long> (long);

void
use (C<int> *c)
{
  declared (1);
  defined (1);
  c->declared_member ();
  c->member_template<int> ();
  c->in_class ();
  external (1);
  instantiated (1);
  specialized (1L);
}

// { dg-final { scan-assembler "weak_reference __Z8declaredIiEvT_\\M" } }
// { dg-final { scan-assembler "weak_reference __ZN1CIiE15declared_memberEv\\M" } }
// { dg-final { scan-assembler "weak_reference __ZN1CIiE15member_templateIiEEvv\\M" } }
// { dg-final { scan-assembler "weak_reference __Z8externalIiEvT_\\M" } }
// { dg-final { scan-assembler "weak_reference __Z11specializedIlEvT_\\M" } }
// { dg-final { scan-assembler-not "weak_reference __Z7defined" } }
// { dg-final { scan-assembler-not "weak_reference __Z12instantiated" } }
