// The class data of a class with a key function is not weak, as with Clang.
// { dg-do compile { target *-*-darwin* } }

struct T { virtual void second (); };
void T::second () { }

// { dg-final { scan-assembler-not "weak_definition\[\t \]+__ZT\[VIS\]1T" } }
