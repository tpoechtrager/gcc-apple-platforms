/* A variadic function of arm64_32 returns an Advanced SIMD tuple of 16
   bytes in x0 and x1, as Clang does.  */
/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

#include <arm_neon.h>

float64x1x2_t f (int, ...);

/*
** g:
**	...
**	bl	_f
**	stp	x0, x1, \[x[0-9]+\]
**	...
*/
void
g (float64x1x2_t *p)
{
  *p = f (1);
}

/*
** h:
**	mov	[wx][01], (0|[wx]zr)
**	mov	[wx][01], (0|[wx]zr)
**	ret
*/
int8x8x2_t
h (int n, ...)
{
  int8x8x2_t r = {0};
  return r;
}

/*
** i:
**	...
**	ldp	x0, x1, \[(sp|x[0-9]+)\]
**	...
*/
float32x2x2_t
i (float32x2x2_t *p, ...)
{
  return *p;
}
