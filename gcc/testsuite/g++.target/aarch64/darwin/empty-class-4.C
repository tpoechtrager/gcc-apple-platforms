// Test that an empty class with a large alignment, and so a large size, is
// not passed by reference on Darwin: it is ignored, as for Clang.
// { dg-do compile }
// { dg-options "-O2" }
// { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } }

struct __attribute__ ((aligned (128))) A {};
struct B {};
struct C { B c[128]; };

/*
** _Z2f1iiiiiii1Aii:
**	mov	w0, w7
**	ret
*/
int
f1 (int i, int j, int k, int l, int m, int n, int o, A x, int p, int q)
{
  return p;
}

/*
** _Z2f2iiiiiii1Aii:
**	ldr	w0, \[sp\]
**	ret
*/
int
f2 (int i, int j, int k, int l, int m, int n, int o, A x, int p, int q)
{
  return q;
}

/* A class that is not empty and larger than 16 bytes is passed by
   reference.  */

/*
** _Z2f3iiiiiii1Cii:
**	ldr	w0, \[sp, 4\]
**	ret
*/
int
f3 (int i, int j, int k, int l, int m, int n, int o, C x, int p, int q)
{
  return q;
}
