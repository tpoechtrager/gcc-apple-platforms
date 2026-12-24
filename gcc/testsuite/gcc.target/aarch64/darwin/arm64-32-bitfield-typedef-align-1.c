/* The alignment of the type of a bit-field does not align an argument of
   arm64_32, as in Clang.  GCC used to stop with an internal error for a
   type with an alignment of more than 16 bytes.  */
/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef unsigned long long ull32 __attribute__ ((aligned (32)));
typedef unsigned int u16 __attribute__ ((aligned (16)));

struct S { ull32 i : 1; };
union U { u16 i : 1; char c; };

void h (struct S);

void
f (struct S s)
{
  h (s);
}

/*
** a:
**	ldr	w0, \[sp, 8\]
**	ret
*/
int
a (int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, int q,
   struct S s, int c)
{
  return c;
}

/*
** b:
**	ldr	w0, \[sp, 8\]
**	ret
*/
int
b (int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, int q,
   union U u, int c)
{
  return c;
}

/*
** v:
**	...
**	ldr	w0, \[x0, 4\]
**	...
*/
int
v (int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  __builtin_va_arg (ap, struct S);
  return __builtin_va_arg (ap, int);
}
