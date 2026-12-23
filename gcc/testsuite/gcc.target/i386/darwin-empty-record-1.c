/* A structure with only unnamed bit-fields is not passed (Clang).  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct S { int : 28; };
struct T { struct S s[2]; int : 3; };
struct B { struct { int : 0; } a; char : 8; };

/*
** f1:
**	movl	(%edi, %eax|4\(%esp\), %eax)
**	ret
*/
int f1 (struct S s, int b) { return b; }

/*
** f2:
**	movl	(%edi, %eax|4\(%esp\), %eax)
**	ret
*/
int f2 (struct T s, int b) { return b; }

/*
** f3:
**	movl	(%edi, %eax|4\(%esp\), %eax)
**	ret
*/
int f3 (struct B s, int b) { return b; }
