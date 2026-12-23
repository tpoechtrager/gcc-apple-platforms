// The thunk of a covariant override of a virtual base's function takes the
// vcall offset, as Clang's does, also through a base that inherits it.
// { dg-do compile { target *-*-darwin* } }

struct A { virtual A *self (); };
struct B : virtual A { int b; };
struct C : B { virtual C *self (); };
struct D : C { int d; };
D d;

// { dg-final { scan-assembler "__ZTcv0_n(24|12)_v0_n(32|16)_N1C4selfEv" } }
// { dg-final { scan-assembler-not "__ZTch0_v0_n(32|16)_N1C4selfEv" } }
