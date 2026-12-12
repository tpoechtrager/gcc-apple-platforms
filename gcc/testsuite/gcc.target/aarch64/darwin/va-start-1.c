/* Test that va_start finds the first unnamed argument at the next multiple
   of 8 bytes after the named arguments, as for Clang.  The named arguments
   end at an offset that is not a multiple of 8 when the last ones on the
   stack are packed scalars, or when the last named argument is in a
   register and packed scalars precede it on the stack.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wno-varargs" } */
/* { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } } */

#include <stdarg.h>

/* The last named argument is a10 (at sp + 1) in va2 and d (in v0) in va3.  */

/*
** va1:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
va1 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
     int a9, ...)
{
  va_list ap;
  va_start (ap, a9);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

/*
** va2:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
va2 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
     char a9, char a10, ...)
{
  va_list ap;
  va_start (ap, a10);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

/*
** va3:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
va3 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
     int a9, double d, ...)
{
  va_list ap;
  va_start (ap, d);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

/* The callers store the unnamed arguments at sp + 8 and sp + 16.  */

/*
** vcall1:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
vcall1 (void)
{
  return va1 (1, 2, 3, 4, 5, 6, 7, 8, 9, 100, 200);
}

/*
** vcall2:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
vcall2 (void)
{
  return va2 (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 100, 200);
}

/*
** vcall3:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
vcall3 (void)
{
  return va3 (1, 2, 3, 4, 5, 6, 7, 8, 9, 1.0, 100, 200);
}
