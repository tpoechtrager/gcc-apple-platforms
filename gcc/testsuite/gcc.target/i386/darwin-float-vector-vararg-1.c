/* An 8-byte floating-point vector as an unnamed argument takes a slot of
   16 bytes, also when it is pushed and in va_arg.  */
/* { dg-do compile { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -msse2" } */
/* { dg-final { check-function-bodies "**" "" } } */

#include <stdarg.h>

typedef _Float16 v4hf __attribute__ ((vector_size (8)));
typedef __bf16 v4bf __attribute__ ((vector_size (8)));
typedef float v2sf __attribute__ ((vector_size (8)));

void f (int, ...);

void
call_hf (v4hf *p)
{
  f (1, *p, 7);
}

void
call_bf (v4bf *p)
{
  f (1, *p, 7);
}

/*
** next_sf:
**	leal	[0-9]+\(%esp\), %eax
**	andl	\$-16, %eax
**	movl	16\(%eax\), %eax
**	ret
*/
int
next_sf (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, v2sf);
  return va_arg (ap, int);
}

/*
** next_hf:
**	leal	[0-9]+\(%esp\), %eax
**	andl	\$-16, %eax
**	movl	16\(%eax\), %eax
**	ret
*/
int
next_hf (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, v4hf);
  return va_arg (ap, int);
}
