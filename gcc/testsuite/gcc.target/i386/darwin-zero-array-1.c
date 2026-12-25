/* x86_64 gives a zero-length array no class, as Clang does.  The array only
   puts the object in memory if it is not aligned for its elements.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct A { float f; int z[0]; };
struct B { float f; struct { int z[0]; } n; float g; };
struct C { float f; char z[0][4]; };
struct D { float f; int z[0][100]; };
struct __attribute__ ((packed)) P { char c; int z[0]; };

/*
** a:
**	ret
*/
float a (struct A s) { return s.f; }

/*
** b:
**	shufps	.*%xmm0.*
**	ret
*/
float b (struct B s) { return s.g; }

/*
** c:
**	ret
*/
float c (struct C s) { return s.f; }

/*
** d:
**	ret
*/
float d (struct D s) { return s.f; }

/*
** p:
**	movsbl	8\(%rsp\), %eax
**	ret
*/
int p (struct P s) { return s.c; }

/*
** ra:
**	movss	\(%rdi\), %xmm0
**	ret
*/
struct A ra (struct A *q) { return *q; }
