/* On the stack, a named complex floating-point argument is a homogeneous
   aggregate and is packed (rule D.15b), a complex integer takes whole slots
   of 8 bytes.  */
/* { dg-do compile } */
/* { dg-require-effective-target lp64 } */
/* { dg-options "-O2" } */
/* { dg-final { check-function-bodies "**" "" "" } } */

#define FILL long, long, long, long, long, long, long, long, \
  double a, double, double, double, double, double, double, double

float re;
_Float16 hre;
int ire;
char tail;

/*
** take_float:
**	...
**	ldr	s[0-9]+, \[sp, 4\]
**	...
**	ldrs?b	w[0-9]+, \[sp, 12\]
**	...
*/
void
take_float (FILL, char c, _Complex float q, char d)
{
  re = __real__ q;
  tail = d;
}

/*
** take_half:
**	...
**	ldr	h[0-9]+, \[sp, 2\]
**	...
**	ldrs?b	w[0-9]+, \[sp, 6\]
**	...
*/
void
take_half (FILL, char c, _Complex _Float16 q, char d)
{
  hre = __real__ q;
  tail = d;
}

/*
** take_int:
**	...
**	ldr	w[0-9]+, \[sp, 8\]
**	...
**	ldrs?b	w[0-9]+, \[sp, 16\]
**	...
*/
void
take_int (FILL, char c, _Complex int q, char d)
{
  ire = __real__ q;
  tail = d;
}
