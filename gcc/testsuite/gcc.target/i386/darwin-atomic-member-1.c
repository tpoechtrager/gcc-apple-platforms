/* x86_64 passes and returns a structure with an _Atomic member or a flexible
   array member in memory, as Clang does.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

struct A { _Atomic int x; };
struct F { int x; char a[]; };
struct G { struct A a; int y; };
struct Z { int x; int a[0]; };

/*
** a1:
**	movl	8\(%rsp\), %eax
**	addl	%edi, %eax
**	ret
*/
int a1 (struct A s, int b) { return s.x + b; }

/*
** a2:
**	movl	8\(%rsp\), %eax
**	addl	%edi, %eax
**	ret
*/
int a2 (struct F s, int b) { return s.x + b; }

/*
** a3:
**	movl	12\(%rsp\), %eax
**	ret
*/
int a3 (struct G s) { return s.y; }

/* r1 and r2 return through the pointer in rdi.
   { dg-final { scan-assembler-times {movq\t%rdi, %rax} 2 } } */
struct A r1 (struct A *p) { return *p; }
struct F r2 (struct F *p) { return *p; }

/* An array of zero elements is not a flexible array member.

** r3:
**	movl	\(%rdi\), %eax
**	ret
*/
struct Z r3 (struct Z *p) { return *p; }
