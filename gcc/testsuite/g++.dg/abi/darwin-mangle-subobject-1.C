// Template arguments that are nullptr or the address of a part of a
// variable, mangled as Clang does.
// { dg-do compile { target { *-*-darwin* && c++20 } } }
// { dg-additional-options "-Wno-pedantic" }

extern int array[4];
extern int grid[2][3];
extern int scalar;
extern int fun ();
struct M { int a; int b[3]; };
extern M m;
extern M ms[3];
struct B1 { int q; };
struct B2 { int w; };
struct Der : B1, B2 { int r; };
extern Der der;
struct AU
{
  int z;
  union { int i; float f; struct { short s, t; }; };
  union { int k[2]; } n;
};
extern AU au;
union U { int : 0; int i; float f; };
extern U u;

template <auto V> struct T { };
template <const int *P> struct C { };
template <int &R> struct Rf { };
template <int (&R)[3]> struct RA { };
struct P { const int *p; };
struct PB { const B2 *p; };
struct PR { int &r; };
struct PN { const int *p; decltype(nullptr) n; const void *q; };
template <P A> struct TP { };
template <PB A> struct TPB { };
template <PR A> struct TPR { };
template <PN A> struct TPN { };
template <class X, const int *Q> struct W { };
template <auto... V> struct Pk { };
template <const int *Q> void fn () { }
template <auto Q> void fa () { }

void f1 (T<nullptr> *) { }
void f2 (T<&array[1]> *) { }
void f3 (T<array> *) { }
void f4 (T<&array> *) { }
void f5 (T<&array[4]> *) { }
void f6 (C<&m.b[2]> *) { }
void f7 (T<&ms[2].b[1]> *) { }
void f8 (T<&grid[0]> *) { }
void f9 (T<&grid[1][3]> *) { }
void f10 (Rf<m.a> *) { }
void f11 (Rf<array[2]> *) { }
void f12 (RA<m.b> *) { }
void f13 (T<&au.t> *) { }
void f14 (T<&au.n.k[1]> *) { }
void f15 (T<&u.f> *) { }
void f16 (T<static_cast<void *> (&array[1])> *) { }
void f17 (T<static_cast<const int *> (&scalar)> *) { }
void f18 (TP<P{array}> *) { }
void f19 (TPB<PB{&der}> *) { }
void f20 (TPR<PR{scalar}> *) { }
void f21 (TPR<PR{m.a}> *) { }
void f22 (TPN<PN{&array[1], nullptr, &scalar}> *) { }
void f23 (Pk<nullptr, &array[1], 1> *) { }
template <class X> void f24 (W<X, &array[1]> *) { }
template void f24<int> (W<int, &array[1]> *);
void
f25 ()
{
  fn<&scalar> ();
  fa<&array[1]> ();
}
void f26 (T<&fun> *) { }

// { dg-final { scan-assembler "__Z2f1P1TILDn0EE:" } }
// { dg-final { scan-assembler "__Z2f2P1TIXadsoiL_Z5arrayE4EEE:" } }
// { dg-final { scan-assembler "__Z2f3P1TIXadsoiL_Z5arrayEEEE:" } }
// { dg-final { scan-assembler "__Z2f4P1TIXadL_Z5arrayEEE:" } }
// { dg-final { scan-assembler "__Z2f5P1TIXadsoiL_Z5arrayE16pEEE:" } }
// { dg-final { scan-assembler "__Z2f6P1CIXadsoKiL_Z1mE12EEE:" } }
// { dg-final { scan-assembler "__Z2f7P1TIXadsoiL_Z2msE40EEE:" } }
// { dg-final { scan-assembler "__Z2f8P1TIXadsoA3_iL_Z4gridEEEE:" } }
// { dg-final { scan-assembler "__Z2f9P1TIXadsoiL_Z4gridE24pEEE:" } }
// { dg-final { scan-assembler "__Z3f10P2RfIXsoiL_Z1mEEEE:" } }
// { dg-final { scan-assembler "__Z3f11P2RfIXsoiL_Z5arrayE8EEE:" } }
// { dg-final { scan-assembler "__Z3f12P2RAIXsoA3_iL_Z1mE4EEE:" } }
// { dg-final { scan-assembler "__Z3f13P1TIXadsosL_Z2auE6_1EEE:" } }
// { dg-final { scan-assembler "__Z3f14P1TIXadsoiL_Z2auE12_EEE:" } }
// { dg-final { scan-assembler "__Z3f15P1TIXadsofL_Z1uE_1EEE:" } }
// { dg-final { scan-assembler "__Z3f16P1TIXcvPvadsoiL_Z5arrayE4EEE:" } }
// { dg-final { scan-assembler "__Z3f17P1TIXcvPKiadL_Z6scalarEEE:" } }
// { dg-final { scan-assembler "__Z3f18P2TPIXtl1PadsoKiL_Z5arrayEEEEE:" } }
// { dg-final { scan-assembler "__Z3f19P3TPBIXtl2PBadsoK2B2L_Z3derE4EEEE:" } }
// { dg-final { scan-assembler "__Z3f20P3TPRIXtl2PRL_Z6scalarEEEE:" } }
// { dg-final { scan-assembler "__Z3f21P3TPRIXtl2PRsoiL_Z1mEEEEE:" } }
// { dg-final { scan-assembler "__Z3f22P3TPNIXtl2PNadsoKiL_Z5arrayE4ELDn0EadL_Z6scalarEEEE:" } }
// { dg-final { scan-assembler "__Z3f23P2PkIJLDn0EXadsoiL_Z5arrayE4EELi1EEE:" } }
// { dg-final { scan-assembler "__Z3f24IiEvP1WIT_XadsoKiL_Z5arrayE4EEE:" } }
// { dg-final { scan-assembler "__Z3f25v:" } }
// { dg-final { scan-assembler "__Z3f26P1TIXadL_Z3funvEEE:" } }
// { dg-final { scan-assembler "__Z2faITnDaXadsoiL_Z5arrayE4EEEvv:" } }
// { dg-final { scan-assembler "__Z2fnIXcvPKiadL_Z6scalarEEEvv:" } }

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
