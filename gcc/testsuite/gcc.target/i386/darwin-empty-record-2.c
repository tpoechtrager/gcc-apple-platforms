/* x86_64 passes and returns an empty structure of more than 16 bytes in
   memory, as Clang does.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct E16 { long : 64; long : 64; };
struct E24 { long : 64; long : 64; long : 64; };
union __attribute__ ((aligned (32))) U32 { long : 64; };

#define ARGS long a, long b, long c, long d, long e, long f

/*
** f1:
**	movq	32\(%rsp\), %rax
**	ret
*/
long f1 (ARGS, struct E24 s, long last) { return last; }

/*
** f2:
**	movq	8\(%rsp\), %rax
**	ret
*/
long f2 (ARGS, struct E16 s, long last) { return last; }

/* r1 takes the hidden pointer in rdi, so the int pointer is in rsi.

** r1:
**	addl	\$1, \(%rsi\)
**	movq	%rdi, %rax
**	ret
*/
struct E24 r1 (int *p) { struct E24 r; ++*p; return r; }

/*
** r2:
**	addl	\$1, \(%rsi\)
**	movq	%rdi, %rax
**	ret
*/
union U32 r2 (int *p) { union U32 r; ++*p; return r; }

/*
** r3:
**	addl	\$1, \(%rdi\)
**	ret
*/
struct E16 r3 (int *p) { struct E16 r; ++*p; return r; }
