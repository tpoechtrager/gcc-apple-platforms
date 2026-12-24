/* A structure of a short vector and a zero-length array is not passed like a
   short vector (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef float v2sf __attribute__ ((vector_size (8)));
struct S { v2sf v; char tail[0]; };

/*
** f:
**	fmov	s0, w0
**	ret
*/
float f (struct S s) { return s.v[0]; }
