/* A homogeneous aggregate on the stack is aligned as its elements are,
   whether it is packed or has a larger alignment (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef float v4sf __attribute__ ((vector_size (16)));
typedef float v2sf __attribute__ ((vector_size (8)));
struct __attribute__ ((packed)) F2 { float x, y; };
struct __attribute__ ((packed)) D2 { double x, y; };
struct __attribute__ ((packed)) V4 { v4sf v; };
struct __attribute__ ((packed)) V2 { v2sf v; };
struct __attribute__ ((aligned (8))) A2 { float x, y; };
struct __attribute__ ((aligned (16))) A4 { float x, y, z, w; };
union __attribute__ ((packed)) U2 { float x[2]; float y; };

#define ARGS \
  float a, float b, float c, float d, float e, float f, float g, float h, \
  float i

/*
** f1:
**	ldr	s0, \[sp, #?8\]
**	ret
*/
float f1 (ARGS, struct F2 s, float last) { return s.y; }

/*
** f1b:
**	ldr	s0, \[sp, #?12\]
**	ret
*/
float f1b (ARGS, struct F2 s, float last) { return last; }

/*
** f2:
**	ldr	d0, \[sp, #?16\]
**	ret
*/
double f2 (ARGS, struct D2 s) { return s.y; }

/*
** f3:
**	ldr	s0, \[sp, #?32\]
**	ret
*/
float f3 (ARGS, struct V4 s, float last) { return last; }

/*
** f4:
**	ldr	s0, \[sp, #?16\]
**	ret
*/
float f4 (ARGS, struct V2 s, float last) { return last; }

/*
** f5:
**	ldr	s0, \[sp, #?12\]
**	ret
*/
float f5 (ARGS, struct A2 s, float last) { return last; }

/*
** f6:
**	ldr	s0, \[sp, #?20\]
**	ret
*/
float f6 (ARGS, struct A4 s, float last) { return last; }

/*
** f7:
**	ldr	s0, \[sp, #?12\]
**	ret
*/
float f7 (ARGS, union U2 s, float last) { return last; }
