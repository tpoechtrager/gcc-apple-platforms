/* A union of long double and a member that is classified as INTEGER in the
   first eightbyte is passed and returned in a general and an SSE register,
   as Clang does on Darwin.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef union { long double l; int i; } U;
typedef struct { U u; } S;

/*
** low:
**	movl	%edi, %eax
**	ret
*/
int low (U u) { return u.i; }

/*
** high:
**	movq	%xmm0, %rax
**	ret
*/
long high (U u) { long x; __builtin_memcpy (&x, (char *) &u + 8, 8); return x; }

/*
** in_struct:
**	movl	%edi, %eax
**	ret
*/
int in_struct (S s) { return s.u.i; }

/*
** ret:
**	movq	8\(%rdi\), %xmm0
**	movq	\(%rdi\), %rax
**	ret
*/
U ret (U *p) { return *p; }
