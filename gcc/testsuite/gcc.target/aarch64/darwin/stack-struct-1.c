/* Test that a structure, union or complex type on the stack takes a slot of
   a multiple of 8 bytes on Darwin, as for Clang, and that an argument
   of a smaller type after it is not packed into the slot.  Homogeneous
   aggregates and scalars are still packed.  The offsets are those that
   Clang uses for arm64-apple-macos.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } } */

struct S1 { char c; };
struct S2 { short s; };
struct S3 { char c[3]; };
struct S12 { int a, b, c; };
union U1 { char c; int i[3]; };
typedef _Complex char CC;
struct A16 { char c; } __attribute__ ((aligned (16)));
struct F1 { float f; };

/*
** fa_S1:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fa_S1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, struct S1 x, int p)
{
  return p;
}

/*
** ca_S1:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fa_S1
**	...
*/
int
ca_S1 (struct S1 *t)
{
  return fa_S1 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_S1:
**	ldr	w0, \[sp, 8\]
**	ret
*/
__attribute__ ((noipa)) int
fb_S1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct S1 x, int p)
{
  return p;
}

/*
** cb_S1:
**	...
**	str	w[0-9]+, \[sp, 8\]
**	...
**	bl	_fb_S1
**	...
*/
int
cb_S1 (struct S1 *t)
{
  return fb_S1 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_S2:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fa_S2 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, struct S2 x, int p)
{
  return p;
}

/*
** ca_S2:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fa_S2
**	...
*/
int
ca_S2 (struct S2 *t)
{
  return fa_S2 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_S2:
**	ldr	w0, \[sp, 8\]
**	ret
*/
__attribute__ ((noipa)) int
fb_S2 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct S2 x, int p)
{
  return p;
}

/*
** cb_S2:
**	...
**	str	w[0-9]+, \[sp, 8\]
**	...
**	bl	_fb_S2
**	...
*/
int
cb_S2 (struct S2 *t)
{
  return fb_S2 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_S3:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fa_S3 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, struct S3 x, int p)
{
  return p;
}

/*
** ca_S3:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fa_S3
**	...
*/
int
ca_S3 (struct S3 *t)
{
  return fa_S3 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_S3:
**	ldr	w0, \[sp, 8\]
**	ret
*/
__attribute__ ((noipa)) int
fb_S3 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct S3 x, int p)
{
  return p;
}

/*
** cb_S3:
**	...
**	str	w[0-9]+, \[sp, 8\]
**	...
**	bl	_fb_S3
**	...
*/
int
cb_S3 (struct S3 *t)
{
  return fb_S3 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_S12:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
fa_S12 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, struct S12 x, int p)
{
  return p;
}

/*
** ca_S12:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	bl	_fa_S12
**	...
*/
int
ca_S12 (struct S12 *t)
{
  return fa_S12 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_S12:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fb_S12 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct S12 x, int p)
{
  return p;
}

/*
** cb_S12:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fb_S12
**	...
*/
int
cb_S12 (struct S12 *t)
{
  return fb_S12 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_U1:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
fa_U1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, union U1 x, int p)
{
  return p;
}

/*
** ca_U1:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	bl	_fa_U1
**	...
*/
int
ca_U1 (union U1 *t)
{
  return fa_U1 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_U1:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fb_U1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, union U1 x, int p)
{
  return p;
}

/*
** cb_U1:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fb_U1
**	...
*/
int
cb_U1 (union U1 *t)
{
  return fb_U1 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_CC:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fa_CC (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, CC x, int p)
{
  return p;
}

/*
** ca_CC:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fa_CC
**	...
*/
int
ca_CC (CC *t)
{
  return fa_CC (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_CC:
**	ldr	w0, \[sp, 8\]
**	ret
*/
__attribute__ ((noipa)) int
fb_CC (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, CC x, int p)
{
  return p;
}

/*
** cb_CC:
**	...
**	str	w[0-9]+, \[sp, 8\]
**	...
**	bl	_fb_CC
**	...
*/
int
cb_CC (CC *t)
{
  return fb_CC (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fa_A16:
**	ldr	w0, \[sp, 32\]
**	ret
*/
__attribute__ ((noipa)) int
fa_A16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, struct A16 x, int p)
{
  return p;
}

/*
** ca_A16:
**	...
**	str	w[0-9]+, \[sp, 32\]
**	...
**	bl	_fa_A16
**	...
*/
int
ca_A16 (struct A16 *t)
{
  return fa_A16 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42);
}

/*
** fb_A16:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
fb_A16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct A16 x, int p)
{
  return p;
}

/*
** cb_A16:
**	...
**	str	w[0-9]+, \[sp, 16\]
**	...
**	bl	_fb_A16
**	...
*/
int
cb_A16 (struct A16 *t)
{
  return fb_A16 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}

/*
** fb_F1:
**	ldr	w0, \[sp, 4\]
**	ret
*/
__attribute__ ((noipa)) int
fb_F1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    double d1, double d2, double d3, double d4, double d5, double d6, double d7,
    double d8, struct F1 x, int p)
{
  return p;
}

/*
** cb_F1:
**	...
**	str	w[0-9]+, \[sp, 4\]
**	...
**	bl	_fb_F1
**	...
*/
int
cb_F1 (struct F1 *t)
{
  return fb_F1 (1, 2, 3, 4, 5, 6, 7, 8,
		1., 2., 3., 4., 5., 6., 7., 8., *t, 42);
}
