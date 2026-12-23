// An inline function is not the key function of a class in Apple's arm64
// and watchOS ABIs.
// { dg-do compile { target { aarch64*-*-darwin* armv7k-*-darwin* } } }

struct S
{
  virtual void first ();
  virtual void second ();
};
inline void S::first () { }

struct T
{
  virtual void first ();
  virtual void second ();
};
inline void T::first () { }
void T::second () { }

// { dg-final { scan-assembler-not "__ZTV1S:" } }
// { dg-final { scan-assembler "\t.globl\[\t \]+__ZTV1T\n" } }
// { dg-final { scan-assembler-not "weak_definition\[\t \]+__ZTV1T" } }
