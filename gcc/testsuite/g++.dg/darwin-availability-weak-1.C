// Weak imports of C++ functions that are newer than the deployment target.
// { dg-do compile { target *-*-darwin* } }
// { dg-options "-O2 -mmacosx-version-min=12.0" }

#define A __attribute__((availability (macos, introduced=27.0)))

struct S
{
  A void method ();
  A void defined ();
  A void in_class () {}
  A virtual void virt ();
  A S ();
};
void S::defined () {}

struct T { A T (); };
T::T () {}

namespace N { A void in_namespace (); }
A void later ();
void later () {}
A inline void inl () {}
A extern int var;

void
use (S *p)
{
  p->method ();
  p->defined ();
  p->in_class ();
  S s;
  T t;
  N::in_namespace ();
  if (&later)
    later ();
  inl ();
  var++;
}

// { dg-final { scan-assembler "weak_reference __ZN1S6methodEv\\M" } }
// { dg-final { scan-assembler "weak_reference __ZN1SC1Ev\\M" } }
// { dg-final { scan-assembler "weak_reference __ZN1N12in_namespaceEv\\M" } }
// { dg-final { scan-assembler "weak_reference _var\\M" } }
// { dg-final { scan-assembler-not "weak\[a-z_\]* __ZN1S7definedEv" } }
// { dg-final { scan-assembler-not "weak\[a-z_\]* __ZN1TC\[12\]Ev" } }
// { dg-final { scan-assembler-not "weak\[a-z_\]* __Z5laterv" } }
