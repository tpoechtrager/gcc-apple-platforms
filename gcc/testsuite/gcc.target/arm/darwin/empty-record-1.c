/* A structure with only unnamed bit-fields is not passed (Clang).  */
/* { dg-do compile } */
/* -g for the labels that check-function-bodies needs.  */
/* { dg-options "-O2 -g" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct S { int : 28; };
struct T { struct S s[2]; int : 3; };
struct B { struct { int : 0; } a; char : 8; };
struct L { int : 32; int : 32; int : 32; int : 32; int : 32; };

/*
** f1:
**	bx	lr
*/
int f1 (struct S s, int b) { return b; }

/*
** f2:
**	bx	lr
*/
int f2 (struct T s, int b) { return b; }

/*
** f3:
**	bx	lr
*/
int f3 (struct B s, int b) { return b; }

/* Returning one does not use memory.

** f4:
**	sub	sp, sp, #[0-9]+
**	add	sp, sp, #[0-9]+
**	bx	lr
*/
struct L f4 (int b) { struct L s; return s; }
