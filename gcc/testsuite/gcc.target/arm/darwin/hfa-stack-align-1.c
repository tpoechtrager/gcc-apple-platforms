/* A homogeneous aggregate on the stack of armv7k is aligned as its elements
   are, whether it is packed or has a larger alignment.  The values are those
   of Clang.  */
/* { dg-do compile { target { armv7k-*-darwin* } } } */
/* -g for the labels that check-function-bodies needs.  */
/* { dg-options "-O2 -g" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef float v4sf __attribute__ ((vector_size (16)));
typedef float v2sf __attribute__ ((vector_size (8)));
struct __attribute__ ((packed)) F2 { float x, y; };
struct __attribute__ ((aligned (8))) A2 { float x, y; };
struct __attribute__ ((aligned (16))) A4 { float x, y, z, w; };
struct V4 { v4sf v; };
struct __attribute__ ((packed)) P4 { v4sf v; };
struct __attribute__ ((packed)) V2 { v2sf v; };
struct __attribute__ ((packed)) D2 { double x, y; };

#define ARGS \
  double a, double b, double c, double d, double e, double f, double g, \
  double h, float i

/*
** f1:
**	vldr(\.32)?	s0, \[sp, #12\]
**	bx	lr
*/
float f1 (ARGS, struct F2 s, float last) { return last; }

/*
** f2:
**	vldr(\.32)?	s0, \[sp, #12\]
**	bx	lr
*/
float f2 (ARGS, struct A2 s, float last) { return last; }

/* GCC copies the structure to an aligned slot of 16 bytes first.

** f3:
**	...
**	vldr(\.32)?	s0, \[sp, #36\]
**	...
**	bx	lr
*/
float f3 (ARGS, struct A4 s, float last) { return last; }

/*
** f4:
**	vldr(\.32)?	s0, \[sp, #32\]
**	bx	lr
*/
float f4 (ARGS, struct V4 s, float last) { return last; }

/*
** f5:
**	vldr(\.32)?	s0, \[sp, #32\]
**	bx	lr
*/
float f5 (ARGS, struct P4 s, float last) { return last; }

/*
** f6:
**	vldr(\.32)?	s0, \[sp, #16\]
**	bx	lr
*/
float f6 (ARGS, struct V2 s, float last) { return last; }

/*
** f7:
**	vldr(\.32)?	s0, \[sp, #24\]
**	bx	lr
*/
float f7 (ARGS, struct D2 s, float last) { return last; }

/*
** f8:
**	vldr(\.32)?	s0, \[sp, #32\]
**	bx	lr
*/
float f8 (ARGS, v4sf s, float last) { return last; }
