/* Unnamed bit-fields do not take part in the classification of x86_64
   arguments (Clang).  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

union U { double d; int : 3; };
union Z { double d; int : 0; };
struct F { float f; int : 32; };
struct D { int : 32; double d; };

/*
** f1:
**	ret
*/
double f1 (union U u) { return u.d; }

/*
** f2:
**	ret
*/
double f2 (union Z u) { return u.d; }

/*
** f3:
**	ret
*/
float f3 (struct F s) { return s.f; }

/*
** f4:
**	ret
*/
double f4 (struct D s) { return s.d; }
