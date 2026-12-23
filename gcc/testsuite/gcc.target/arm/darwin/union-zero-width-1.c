/* A zero-width bit-field does not keep a union of armv7k from being a
   homogeneous floating-point aggregate (Clang).  */
/* { dg-do compile { target { armv7k-*-darwin* } } } */
/* -g for the labels that check-function-bodies needs.  */
/* { dg-options "-O2 -g" } */
/* { dg-final { check-function-bodies "**" "" } } */

union U { double d; int : 0; };
union D2 { double d[2]; int : 0; };

/*
** f1:
**	bx	lr
*/
double f1 (union U u) { return u.d; }

/*
** f2:
**	vmov(\.f64)?	d0, d1
**	...
**	bx	lr
*/
double f2 (union D2 u) { return u.d[1]; }
