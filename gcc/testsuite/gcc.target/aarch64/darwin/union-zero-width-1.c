/* A zero-width bit-field does not keep a union from being a homogeneous
   floating-point aggregate (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

union U { double d; int : 0; };
union D2 { double d[2]; int : 0; };

/*
** f1:
**	ret
*/
double f1 (union U u) { return u.d; }

/*
** f2:
**	fmov	d0, d1
**	ret
*/
double f2 (union D2 u) { return u.d[1]; }
