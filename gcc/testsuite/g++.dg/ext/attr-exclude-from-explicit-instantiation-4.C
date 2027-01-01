// { dg-do compile { target c++11 } }
// The combination that libc++ uses: hidden visibility, the attribute and an
// ABI tag, on members of a class with an explicit instantiation declaration.

#define HIDE \
  __attribute__ ((__visibility__ ("hidden"), \
		  __exclude_from_explicit_instantiation__, __abi_tag__ ("v1")))

template<class T>
struct __attribute__ ((__visibility__ ("default"))) S
{
  HIDE void h () {}
  HIDE void early () {}
  HIDE static void st ();
  void plain ();
};

template<class T> void S<T>::st () {}

void before (S<long> &s) { s.early (); }

extern template struct S<long>;

void
use (S<long> &s)
{
  s.h ();
  s.st ();
  s.plain ();
}

// { dg-final { scan-assembler "_ZN1SIlE1hB2v1Ev:" } }
// { dg-final { scan-assembler "_ZN1SIlE5earlyB2v1Ev:" } }
// { dg-final { scan-assembler "_ZN1SIlE2stB2v1Ev:" } }
// { dg-final { scan-assembler "(hidden|private_extern)\[ \t\]+_?_ZN1SIlE1hB2v1Ev" } }
// { dg-final { scan-assembler "(hidden|private_extern)\[ \t\]+_?_ZN1SIlE5earlyB2v1Ev" } }
// { dg-final { scan-assembler "(hidden|private_extern)\[ \t\]+_?_ZN1SIlE2stB2v1Ev" } }
// { dg-final { scan-assembler-not "_ZN1SIlE5plainEv:" } }
