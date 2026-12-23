/* A vector of at most 32 bits is passed like a 32-bit integer, and returned in
   v0 if it has one element or floating-point elements (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef signed char v2qi __attribute__ ((vector_size (2)));
typedef int v1si __attribute__ ((vector_size (4)));
typedef float v1sf __attribute__ ((vector_size (4)));
typedef __fp16 v2hf __attribute__ ((vector_size (4)));

/*
** a1:
**	...
**	(fmov	s0, w0|str	w0, \[sp, #?[0-9]+\])
**	...
**	ret
*/
float a1 (v1sf x) { return x[0]; }

/*
** a2:
**	...
**	str	w1, \[x0\]
**	...
**	ret
*/
void a2 (v2hf *p, v2hf x) { *p = x; }

/*
** s1:
**	ldrb	w0, \[sp, #?4\]
**	ret
*/
int s1 (long a, long b, long c, long d, long e, long f, long g, long h,
	v2qi x, v2qi y)
{
  return (unsigned char) y[0];
}

/*
** r1:
**	...
**	ldr	s0, \[x0\]
**	...
**	ret
*/
v1sf r1 (v1sf *p) { return *p; }

/*
** r2:
**	ldr	s0, \[x0\]
**	ret
*/
v1si r2 (v1si *p) { return *p; }

/*
** r3:
**	...
**	ldr	s0, \[x0\]
**	...
**	ret
*/
v2hf r3 (v2hf *p) { return *p; }
