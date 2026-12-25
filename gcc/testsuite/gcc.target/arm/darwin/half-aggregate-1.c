/* armv7k passes and returns a structure of half-precision members in core
   registers, as Clang does.  */
/* { dg-do compile { target { armv7k-*-darwin* } } } */
/* { dg-options "-O2 -g" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct A { _Float16 h; };
struct B { __bf16 x, y; };

/*
** f1:
**	mov	r0, r1
**	bx	lr
*/
int f1 (struct A s, int b) { return b; }

/*
** f2:
**	...
**	mov	r0, r1
**	...
**	bx	lr
*/
int f2 (struct B s, int b) { return b; }

/* f3 and f4 return in r0.
   { dg-final { scan-assembler-not {vld1} } } */
struct A f3 (struct A *p) { return *p; }
struct B f4 (struct B *p) { return *p; }
