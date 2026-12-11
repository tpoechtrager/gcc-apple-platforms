// Test that an inline function cannot be the key function of a class on
// armv7k: the table of virtual functions is emitted with every use of the
// class, as a weak definition.
// { dg-do compile }
// { dg-options "-arch armv7k" }

struct S
{
  virtual void f ();
  virtual void g ();
};

inline void S::f () {}

void S::g () {}

// The key function is g, which is not inline.
// { dg-final { scan-assembler-not "weak_definition\t__ZTV1S" } }
// { dg-final { scan-assembler "__ZTV1S:" } }

S s;
