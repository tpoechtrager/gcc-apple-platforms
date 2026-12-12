// Test that an empty class takes no stack slot on Darwin, when the
// registers are used up: the next argument is at sp, as for Clang.
// { dg-do compile }
// { dg-options "-O2" }
// { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } }

struct B {};
struct A16 {} __attribute__ ((aligned (16)));

/*
** _Z2s1iiiiiiii1Bii:
**	ldr	w0, \[sp, 4\]
**	ret
*/
int
s1 (int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7,
    B x, int s, int t)
{
  return t;
}

/*
** _Z2s2iiiiiiii3A16ii:
**	ldr	w0, \[sp, 4\]
**	ret
*/
int
s2 (int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7,
    A16 x, int s, int t)
{
  return t;
}

/* The seven registers w0 to w6 and w7 for the argument after the class.  */

/*
** _Z2s3iiiiiii1Bii:
**	ldr	w0, \[sp\]
**	ret
*/
int
s3 (int a0, int a1, int a2, int a3, int a4, int a5, int a6, B x, int s, int t)
{
  return t;
}
