/* Without SSE, a vector of float, double or integers with 16 bytes or more
   has a stack alignment of 4 bytes, as in Clang.  */
/* { dg-do compile { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -mno-sse -mno-mmx -fomit-frame-pointer -Wno-psabi" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef float v4sf __attribute__ ((vector_size (16)));
typedef double v2df __attribute__ ((vector_size (16)));
typedef int v4si __attribute__ ((vector_size (16)));
typedef double v4df __attribute__ ((vector_size (32)));

void f (int, v4sf, int);
void g (int, ...);

/* The vector lies directly behind the first argument.

** call_named:
**	...
**	pushl	\$77
**	pushl	12\(%eax\)
**	pushl	8\(%eax\)
**	pushl	4\(%eax\)
**	pushl	\(%eax\)
**	pushl	\$1
**	call	_f
**	...
**	ret
*/
void
call_named (v4sf *p)
{
  f (1, *p, 77);
}

/*
** call_unnamed:
**	...
**	pushl	\$77
**	pushl	12\(%eax\)
**	pushl	8\(%eax\)
**	pushl	4\(%eax\)
**	pushl	\(%eax\)
**	pushl	\$1
**	call	_g
**	...
**	ret
*/
void
call_unnamed (v4si *p)
{
  g (1, *p, 77);
}

/*
** named_sf:
**	subl	\$28, %esp
**	movl	52\(%esp\), %eax
**	addl	\$28, %esp
**	ret
*/
int named_sf (int a, v4sf v, int c) { return c; }

/*
** named_df:
**	subl	\$28, %esp
**	movl	52\(%esp\), %eax
**	addl	\$28, %esp
**	ret
*/
int named_df (int a, v2df v, int c) { return c; }

/*
** named_si:
**	subl	\$28, %esp
**	movl	52\(%esp\), %eax
**	addl	\$28, %esp
**	ret
*/
int named_si (int a, v4si v, int c) { return c; }

/*
** named_v4df:
**	subl	\$44, %esp
**	movl	84\(%esp\), %eax
**	addl	\$44, %esp
**	ret
*/
int named_v4df (int a, v4df v, int c) { return c; }

/*
** next:
**	movl	24\(%esp\), %eax
**	ret
*/
int
next (int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  (void) __builtin_va_arg (ap, v4sf);
  return __builtin_va_arg (ap, int);
}
