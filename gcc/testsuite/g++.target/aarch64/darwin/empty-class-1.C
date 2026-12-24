// Test that an empty class is not passed to a function on Darwin: the
// next argument is in w1.  Clang does the same, and ignores a class with
// an empty base, an empty [[no_unique_address]] member or only unnamed
// bit-fields.  A class with an empty data member, or an array of empty
// classes, is not empty for Clang and takes a register.
// { dg-do compile }
// { dg-options "-std=c++20 -O2" }
// { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } }

struct B {};
struct A16 {} __attribute__ ((aligned (16)));
struct D : B {};
struct DD : D { int : 3; };
struct M { [[no_unique_address]] B b; };
struct U { int : 5; };
struct Z { int : 0; };
union UN {};
struct W { B b; };
struct AR { B a[2]; };
struct E2 { B a; B b; };
struct M2 { [[no_unique_address]] B b; int x; };
struct U2 { UN u; };

#define F(n, T) \
  int n (int o, T x, int p) { return p; }

/*
** _Z2fBi1Bi:
**	mov	w0, w1
**	ret
*/
F (fB, B)

/*
** _Z4fA16i3A16i:
**	mov	w0, w1
**	ret
*/
F (fA16, A16)

/*
** _Z2fDi1Di:
**	mov	w0, w1
**	ret
*/
F (fD, D)

/*
** _Z3fDDi2DDi:
**	mov	w0, w1
**	ret
*/
F (fDD, DD)

/*
** _Z2fMi1Mi:
**	mov	w0, w1
**	ret
*/
F (fM, M)

/*
** _Z2fUi1Ui:
**	mov	w0, w1
**	ret
*/
F (fU, U)

/*
** _Z2fZi1Zi:
**	mov	w0, w1
**	ret
*/
F (fZ, Z)

/*
** _Z3fUNi2UNi:
**	mov	w0, w1
**	ret
*/
F (fUN, UN)

/*
** _Z2fWi1Wi:
**	mov	w0, w2
**	ret
*/
F (fW, W)

/*
** _Z3fARi2ARi:
**	mov	w0, w2
**	ret
*/
F (fAR, AR)

/*
** _Z3fE2i2E2i:
**	mov	w0, w2
**	ret
*/
F (fE2, E2)

/*
** _Z3fM2i2M2i:
**	mov	w0, w2
**	ret
*/
F (fM2, M2)

/*
** _Z3fU2i2U2i:
**	mov	w0, w2
**	ret
*/
F (fU2, U2)
