/* A structure with only unnamed bit-fields is not passed (Clang).  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct S { int : 28; };
struct T { struct S s[2]; int : 3; };
struct B { struct { int : 0; } a; char : 8; };

/*
** f1:
**	ret
*/
int f1 (struct S s, int b) { return b; }

/*
** f2:
**	ret
*/
int f2 (struct T s, int b) { return b; }

/*
** f3:
**	ret
*/
int f3 (struct B s, int b) { return b; }
