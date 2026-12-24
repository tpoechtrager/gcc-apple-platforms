/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" } } */

#define EIGHT_INTS int a, int b, int c, int d, int e, int f, int g, int h

typedef struct __attribute__((aligned (16))) { int a, b, c, d; } aligned;

extern void take_aligned (EIGHT_INTS, int, aligned, int);
extern void take_pointer (EIGHT_INTS, void *, int);
extern void take_reg_pointer (void *);

/*
** spill_aligned:
**	...
**	stp	x0, x1, \[sp, 16\]
**	...
**	str	w[0-9]+, \[sp, 32\]
**	...
**	bl	_take_aligned
**	...
*/
void
spill_aligned (aligned x)
{
  take_aligned (1, 2, 3, 4, 5, 6, 7, 8, 9, x, 10);
}

void
spill_pointer (void *p, int i)
{
  take_pointer (1, 2, 3, 4, 5, 6, 7, 8, p, i);
}

/* { dg-final { scan-assembler {stp\s+w0, w1, \[sp\]} } } */

/*
** pass_pointer:
**	uxtw	x0, w0
**	b	_take_reg_pointer
*/
void
pass_pointer (unsigned long long x)
{
  take_reg_pointer ((void *) (unsigned long) x);
}

/*
** return_pointer:
**	uxtw	x0, w0
**	ret
*/
void *
return_pointer (unsigned long long x)
{
  return (void *) (unsigned long) x;
}

int
read_aligned (__builtin_va_list ap)
{
  return __builtin_va_arg (ap, aligned).a;
}

/* { dg-final { scan-assembler {and\s+(x[0-9]+, x[0-9]+, 4294967280|w[0-9]+, w[0-9]+, -16)} } } */
