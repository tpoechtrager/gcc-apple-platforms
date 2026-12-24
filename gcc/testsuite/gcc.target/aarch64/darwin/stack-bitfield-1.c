/* An alignment that the user gave to a structure with bit-fields counts
   for its place on the stack, as for Clang.  The offsets are those of
   Clang.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" "" { target lp64 } } } */

struct __attribute__ ((aligned (16))) B { int a : 3; int b : 20; int c : 9; };
struct __attribute__ ((aligned (8))) P
{
  char k;
  int a : 30 __attribute__ ((packed));
};

/*
** callee_b:
**	ldr	w0, \[sp, 32\]
**	ret
*/
__attribute__ ((noipa)) int
callee_b (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
	  int a9, struct B x, int p)
{
  return p;
}

/*
** caller_b:
**	...
**	str	w[0-9]+, \[sp, 32\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 16\]
**	...
**	bl	_callee_b
**	...
*/
int
caller_b (struct B *t)
{
  return callee_b (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 42) + 1;
}

/*
** callee_p:
**	ldr	w0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) int
callee_p (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
	  int a9, struct P x, int p)
{
  return p;
}
