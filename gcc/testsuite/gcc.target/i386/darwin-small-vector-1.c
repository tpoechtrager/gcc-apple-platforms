/* i386 passes an 8-byte floating-point vector like a 16-byte vector, and
   returns a vector of one element in eax and edx and other 8-byte vectors in
   memory (Clang).  */
/* { dg-do compile { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* { dg-final { check-function-bodies "**" "" } } */

typedef float v2sf __attribute__ ((vector_size (8)));
typedef int v2si __attribute__ ((vector_size (8)));
typedef float v1sf __attribute__ ((vector_size (4)));
typedef long long v1di __attribute__ ((vector_size (8)));

/* a1 reads its argument from xmm0.
   { dg-final { scan-assembler {%xmm0} } } */
float a1 (v2sf x) { return x[0]; }

/*
** r1:
**	...
**	movl	\(%eax\), %eax
**	...
**	ret
*/
v1sf r1 (v1sf *p) { return *p; }

/* r2, r3 and r4 return through a hidden pointer.
   { dg-final { scan-assembler-times {ret\t\$4} 2 } } */
v2sf r2 (v2sf *p) { return *p; }
v2si r3 (v2si *p) { return *p; }

/*
** r5:
**	movl	4\(%esp\), %eax
**	movl	4\(%eax\), %edx
**	movl	\(%eax\), %eax
**	ret
*/
v1di r5 (v1di *p) { return *p; }

/* The fifth vector is on the stack, at an offset that 16 bytes align.

** s1:
**	subl	\$36, %esp
**	flds	56\(%esp\)
**	addl	\$36, %esp
**	ret
*/
float s1 (v2sf a, v2sf b, v2sf c, v2sf d, int i, v2sf e) { return e[0]; }
