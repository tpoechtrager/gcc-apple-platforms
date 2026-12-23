/* A homogeneous union is packed on the stack by its natural size and
   alignment, as a homogeneous structure is (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

union F1 { float m[1]; };
union F3 { float m[3]; float a; };
union D2 { double m[2]; double a; };
union H2 { __fp16 m[2]; };
typedef float v2sf __attribute__ ((vector_size (8)));
union V2 { v2sf v; };

#define ARGS \
  float a, float b, float c, float d, float e, float f, float g, float h, \
  float i

/*
** f1:
**	ldr	s0, \[sp, #?8\]
**	ret
*/
float f1 (ARGS, union F1 u, float last) { return last; }

/*
** f2:
**	ldr	s0, \[sp, #?16\]
**	ret
*/
float f2 (ARGS, union F3 u, float last) { return last; }

/*
** f3:
**	ldr	s0, \[sp, #?24\]
**	ret
*/
float f3 (ARGS, union D2 u, float last) { return last; }

/*
** f4:
**	ldr	s0, \[sp, #?8\]
**	ret
*/
float f4 (ARGS, union H2 u, float last) { return last; }

/*
** f5:
**	ldr	s0, \[sp, #?16\]
**	ret
*/
float f5 (ARGS, union V2 u, float last) { return last; }
