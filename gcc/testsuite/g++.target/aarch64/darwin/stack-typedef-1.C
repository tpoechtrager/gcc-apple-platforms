// An alignment that a typedef gives to a structure does not change where
// Clang for Darwin passes it.  The offsets are those of Clang.
// { dg-do compile }
// { dg-options "-O2" }
// { dg-final { check-function-bodies "**" "" "" { target lp64 } } }

#include <stdarg.h>

extern "C"
{
struct S8 { long long x, y; };
typedef __attribute__ ((__aligned__ (8))) struct S8 O8;
struct S16 { long long x, y; };
typedef __attribute__ ((__aligned__ (16))) struct S16 O16;
struct S32 { long long x, y; };
typedef __attribute__ ((__aligned__ (32))) struct S32 O32;
struct S64 { long long x, y; };
typedef __attribute__ ((__aligned__ (64))) struct S64 O64;

void h (int, int, int, int, int, int, int, int, int, void *);
void h8 (int, int, int, int, int, int, int, int, int, O8, int);
void v8 (int, ...);
void h16 (int, int, int, int, int, int, int, int, int, O16, int);
void v16 (int, ...);
void h32 (int, int, int, int, int, int, int, int, int, O32, int);
void v32 (int, ...);
void h64 (int, int, int, int, int, int, int, int, int, O64, int);
void v64 (int, ...);

/*
** callee_x8:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_x8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O8 x, int p)
{
  return x.y;
}

/*
** callee_p8:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_p8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O8 x, int p)
{
  return p;
}

/*
** caller8:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_h8
**	...
*/
void
caller8 (O8 *t)
{
  h8 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_caller8:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_v8
**	...
*/
void
var_caller8 (O8 *t)
{
  v8 (1, 2, *t);
}

/*
** var_callee8:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_callee8 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  O8 x = va_arg (ap, O8);
  va_end (ap);
  return x.y;
}

/*
** callee_x16:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_x16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O16 x, int p)
{
  return x.y;
}

/*
** callee_p16:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_p16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O16 x, int p)
{
  return p;
}

/*
** caller16:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_h16
**	...
*/
void
caller16 (O16 *t)
{
  h16 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_caller16:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_v16
**	...
*/
void
var_caller16 (O16 *t)
{
  v16 (1, 2, *t);
}

/*
** var_callee16:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_callee16 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  O16 x = va_arg (ap, O16);
  va_end (ap);
  return x.y;
}

/*
** callee_x32:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_x32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O32 x, int p)
{
  return x.y;
}

/*
** callee_p32:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_p32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O32 x, int p)
{
  return p;
}

/*
** caller32:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_h32
**	...
*/
void
caller32 (O32 *t)
{
  h32 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_caller32:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_v32
**	...
*/
void
var_caller32 (O32 *t)
{
  v32 (1, 2, *t);
}

/*
** var_callee32:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_callee32 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  O32 x = va_arg (ap, O32);
  va_end (ap);
  return x.y;
}

/*
** callee_x64:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_x64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O64 x, int p)
{
  return x.y;
}

/*
** callee_p64:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_p64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, O64 x, int p)
{
  return p;
}

/*
** caller64:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_h64
**	...
*/
void
caller64 (O64 *t)
{
  h64 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_caller64:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_v64
**	...
*/
void
var_caller64 (O64 *t)
{
  v64 (1, 2, *t);
}

/*
** var_callee64:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_callee64 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  O64 x = va_arg (ap, O64);
  va_end (ap);
  return x.y;
}

}
