/* A zero-length array member keeps a structure from being a homogeneous
   aggregate, as in Clang.  A member that holds no data is ignored.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct A { float z[0]; float a, b; };
struct C { _Complex float c; float z[0]; };
struct B { struct { int z[0]; } n; float a, b; };

/*
** a:
**	lsr	x0, x0, #?32
**	fmov	s0, w0
**	ret
*/
float a (struct A s) { return s.b; }

/*
** c:
**	fmov	s0, w0
**	ret
*/
float c (struct C s) { return __real__ s.c; }

/*
** b:
**	fmov	s0, s1
**	ret
*/
float b (struct B s) { return s.b; }

/* A flexible array member of an empty type is not a member without data.

** d:
**	sub	sp, sp, #16
**	str	x0, \[sp, 8\]
**	ldr	s0, \[sp, 12\]
**	add	sp, sp, 16
**	ret
*/
struct D { float a, b; struct {} z[]; };
float d (struct D s) { return s.b; }
