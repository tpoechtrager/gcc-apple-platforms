// Test that va_start finds the first unnamed argument at the next multiple
// of 8 bytes when the last named argument is an empty class, as for Clang.
// The class takes no space, and the named arguments end after a packed
// scalar on the stack.
// { dg-do compile }
// { dg-options "-O2 -Wno-varargs" }
// { dg-final { check-function-bodies "**" "" "" { target *-*-darwin* } } }

#include <stdarg.h>

struct B {};
struct A16 {} __attribute__ ((aligned (16)));

/*
** _Z2v9iiiiiiiii1Bz:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
v9 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
    int a9, B b, ...)
{
  va_list ap;
  va_start (ap, b);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

/*
** _Z3v9ciiiiiiiic1Bz:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
v9c (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
     char a9, B b, ...)
{
  va_list ap;
  va_start (ap, b);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

/*
** _Z3v9aiiiiiiiic3A16z:
**	...
**	ldr	w0, \[sp, 24\]
**	...
*/
int
v9a (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8,
     char a9, A16 b, ...)
{
  va_list ap;
  va_start (ap, b);
  int r = va_arg (ap, int);
  va_end (ap);
  return r;
}

// The callers store the unnamed arguments at sp + 8 and sp + 16.

int v9 (int, int, int, int, int, int, int, int, int, B, ...);
int v9c (int, int, int, int, int, int, int, int, char, B, ...);
int v9a (int, int, int, int, int, int, int, int, char, A16, ...);

/*
** _Z5call9v:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
call9 ()
{
  return v9 (1, 2, 3, 4, 5, 6, 7, 8, 9, B (), 100, 200);
}

/*
** _Z6call9cv:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
call9c ()
{
  return v9c (1, 2, 3, 4, 5, 6, 7, 8, 9, B (), 100, 200);
}

/*
** _Z6call9av:
**	...
**	str	w0, \[sp, 16\]
**	mov	w0, 100
**	str	w0, \[sp, 8\]
**	...
*/
int
call9a ()
{
  return v9a (1, 2, 3, 4, 5, 6, 7, 8, 9, A16 (), 100, 200);
}
