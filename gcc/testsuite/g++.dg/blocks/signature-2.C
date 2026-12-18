/* The signature of a block for many types is the same as Clang's
   (the expected strings come from Clang 23).  */
/* { dg-do run { target c++11 } } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-require-effective-target lp64 } */

#include <stdio.h>
#include <string.h>
#include <stddef.h>

/* On Darwin, a block pointer in a signature carries its own signature, as
   with Clang.  */
#ifdef __APPLE__
# define BLOCK_VOID "@?<v@?>"
#else
# define BLOCK_VOID "@?"
#endif

struct A { int a; char b; };
struct B : A { double d; };
struct V { virtual void f(); int x; };
struct D { int x; D(const D&); ~D(); };
struct Dt { D d; char c; };
struct M { int m; static int s; void f(); };
class K { int p; public: int q; };
struct EmptyB {};
struct DE : EmptyB { int z; };
template <class T> struct TT { T t; };
namespace N { struct In { int a; }; }
enum E1 { e1a, e1b }; enum class E2 : char { a }; enum E3 : unsigned { e3a }; enum E4 { e4n = -1 };
struct Un { union { int a; char b; }; int c; };
struct Ref { int &r; };
typedef void (^blk)(void);
void V::f() {} int M::s; void M::f() {} D::D(const D&) {} D::~D() {}

struct BL { void *isa; int flags; int reserved; void *invoke; unsigned long *desc; };
static const char *
sig (void *b)
{
 struct BL *l = (struct BL *) b;
 if (!(l->flags & (1 << 30)))
    return "(none)";
 unsigned long *d = l->desc + 2;
 if (l->flags & (1 << 25))
    d += 2;
 return *(const char **) d;
}

typedef A T0;
T0 (^r0)(void) = ^T0(void) { return *(T0*)0; };
void (^m0)(int, T0, char) = ^(int p, T0 x, char q) { };
typedef B T1;
T1 (^r1)(void) = ^T1(void) { return *(T1*)0; };
void (^m1)(int, T1, char) = ^(int p, T1 x, char q) { };
typedef V T2;
T2 (^r2)(void) = ^T2(void) { return *(T2*)0; };
void (^m2)(int, T2, char) = ^(int p, T2 x, char q) { };
typedef D T3;
void (^m3)(int, T3, char) = ^(int p, T3 x, char q) { };
typedef Dt T4;
void (^m4)(int, T4, char) = ^(int p, T4 x, char q) { };
typedef M T5;
T5 (^r5)(void) = ^T5(void) { return *(T5*)0; };
void (^m5)(int, T5, char) = ^(int p, T5 x, char q) { };
typedef DE T7;
T7 (^r7)(void) = ^T7(void) { return *(T7*)0; };
void (^m7)(int, T7, char) = ^(int p, T7 x, char q) { };
typedef TT<int> T8;
T8 (^r8)(void) = ^T8(void) { return *(T8*)0; };
void (^m8)(int, T8, char) = ^(int p, T8 x, char q) { };
typedef TT<A> T9;
T9 (^r9)(void) = ^T9(void) { return *(T9*)0; };
void (^m9)(int, T9, char) = ^(int p, T9 x, char q) { };
typedef N::In T10;
T10 (^r10)(void) = ^T10(void) { return *(T10*)0; };
void (^m10)(int, T10, char) = ^(int p, T10 x, char q) { };
typedef E1 T11;
T11 (^r11)(void) = ^T11(void) { return *(T11*)0; };
void (^m11)(int, T11, char) = ^(int p, T11 x, char q) { };
typedef E2 T12;
T12 (^r12)(void) = ^T12(void) { return *(T12*)0; };
void (^m12)(int, T12, char) = ^(int p, T12 x, char q) { };
typedef E3 T13;
T13 (^r13)(void) = ^T13(void) { return *(T13*)0; };
void (^m13)(int, T13, char) = ^(int p, T13 x, char q) { };
typedef E4 T14;
T14 (^r14)(void) = ^T14(void) { return *(T14*)0; };
void (^m14)(int, T14, char) = ^(int p, T14 x, char q) { };
typedef Ref T16;
T16 (^r16)(void) = ^T16(void) { return *(T16*)0; };
void (^m16)(int, T16, char) = ^(int p, T16 x, char q) { };
typedef A & T17;
void (^m17)(int, T17, char) = ^(int p, T17 x, char q) { };
typedef const A & T18;
void (^m18)(int, T18, char) = ^(int p, T18 x, char q) { };
typedef A && T19;
void (^m19)(int, T19, char) = ^(int p, T19 x, char q) { };
typedef int & T20;
void (^m20)(int, T20, char) = ^(int p, T20 x, char q) { };
typedef bool T21;
T21 (^r21)(void) = ^T21(void) { return *(T21*)0; };
void (^m21)(int, T21, char) = ^(int p, T21 x, char q) { };
typedef char16_t T22;
T22 (^r22)(void) = ^T22(void) { return *(T22*)0; };
void (^m22)(int, T22, char) = ^(int p, T22 x, char q) { };
typedef wchar_t T24;
T24 (^r24)(void) = ^T24(void) { return *(T24*)0; };
void (^m24)(int, T24, char) = ^(int p, T24 x, char q) { };
typedef decltype(nullptr) T25;
T25 (^r25)(void) = ^T25(void) { return *(T25*)0; };
void (^m25)(int, T25, char) = ^(int p, T25 x, char q) { };
typedef int M::* T26;
T26 (^r26)(void) = ^T26(void) { return *(T26*)0; };
void (^m26)(int, T26, char) = ^(int p, T26 x, char q) { };
typedef void (M::*T27)();
T27 (^r27)(void) = ^T27(void) { return *(T27*)0; };
void (^m27)(int, T27, char) = ^(int p, T27 x, char q) { };
typedef B * T29;
T29 (^r29)(void) = ^T29(void) { return *(T29*)0; };
void (^m29)(int, T29, char) = ^(int p, T29 x, char q) { };
typedef D & T32;
void (^m32)(int, T32, char) = ^(int p, T32 x, char q) { };
typedef blk T33;
T33 (^r33)(void) = ^T33(void) { return *(T33*)0; };
void (^m33)(int, T33, char) = ^(int p, T33 x, char q) { };
static int bad;
static void
check (const char *n, void *b, const char *want)
{
 const char *got = sig (b);
 if (strcmp (got, want))
    {
      printf ("%s: got %s want %s\n", n, got, want);
      bad = 1;
    }
}

int
main (void)
{
  check ("m0", (void *) m0, "v24@?0i8{A=ic}12c20");
  check ("r0", (void *) r0, "{A=ic}8@?0");
  check ("m1", (void *) m1, "v32@?0i8{B=icd}12c28");
  check ("r1", (void *) r1, "{B=icd}8@?0");
  check ("m2", (void *) m2, "v32@?0i8{V=^^?i}12c28");
  check ("r2", (void *) r2, "{V=^^?i}8@?0");
  check ("m3", (void *) m3, "v20@?0i8{D=i}12c16");
  check ("m4", (void *) m4, "v24@?0i8{Dt={D=i}c}12c20");
  check ("m5", (void *) m5, "v20@?0i8{M=i}12c16");
  check ("r5", (void *) r5, "{M=i}8@?0");
  check ("m7", (void *) m7, "v20@?0i8{DE=i}12c16");
  check ("r7", (void *) r7, "{DE=i}8@?0");
  check ("m8", (void *) m8, "v20@?0i8{TT<int>=i}12c16");
  check ("r8", (void *) r8, "{TT<int>=i}8@?0");
  check ("m9", (void *) m9, "v24@?0i8{TT<A>={A=ic}}12c20");
  check ("r9", (void *) r9, "{TT<A>={A=ic}}8@?0");
  check ("m10", (void *) m10, "v20@?0i8{In=i}12c16");
  check ("r10", (void *) r10, "{In=i}8@?0");
  check ("m11", (void *) m11, "v20@?0i8i12c16");
  check ("r11", (void *) r11, "i8@?0");
  check ("m12", (void *) m12, "v20@?0i8c12c16");
  check ("r12", (void *) r12, "c8@?0");
  check ("m13", (void *) m13, "v20@?0i8I12c16");
  check ("r13", (void *) r13, "I8@?0");
  check ("m14", (void *) m14, "v20@?0i8i12c16");
  check ("r14", (void *) r14, "i8@?0");
  check ("m16", (void *) m16, "v24@?0i8{Ref=^i}12c20");
  check ("r16", (void *) r16, "{Ref=^i}8@?0");
  check ("m17", (void *) m17, "v24@?0i8^{A=ic}12c20");
  check ("m18", (void *) m18, "v24@?0i8^{A=ic}12c20");
  check ("m19", (void *) m19, "v24@?0i8^{A=ic}12c20");
  check ("m20", (void *) m20, "v24@?0i8^i12c20");
  check ("m21", (void *) m21, "v20@?0i8B12c16");
  check ("r21", (void *) r21, "B8@?0");
  check ("m22", (void *) m22, "v20@?0i8S12c16");
  check ("r22", (void *) r22, "S8@?0");
  check ("m24", (void *) m24, "v20@?0i8i12c16");
  check ("r24", (void *) r24, "i8@?0");
  check ("m25", (void *) m25, "v24@?0i8*12c20");
  check ("r25", (void *) r25, "*8@?0");
  check ("m26", (void *) m26, "v24@?0i812c20");
  check ("r26", (void *) r26, "8@?0");
  check ("m27", (void *) m27, "v32@?0i812c28");
  check ("r27", (void *) r27, "8@?0");
  check ("m29", (void *) m29, "v24@?0i8^{B=icd}12c20");
  check ("r29", (void *) r29, "^{B=icd}8@?0");
  check ("m32", (void *) m32, "v24@?0i8^{D=i}12c20");
  check ("m33", (void *) m33, "v24@?0i8" BLOCK_VOID "12c20");
  check ("r33", (void *) r33, BLOCK_VOID "8@?0");
  return bad;
}
