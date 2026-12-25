/* A named _BitInt of fewer than 32 bits that does not have the width of
   _Bool, char or short is passed on the stack like an int, as Clang does:
   in a slot of four bytes, extended to 32 bits.  */
/* { dg-do compile } */
/* { dg-options "-O2 -std=c23" } */
/* { dg-final { check-function-bodies "**" "" } } */

#define EIGHT long a, long b, long c, long d, long e, long f, long g, long h

/*
** after_char:
**	ldrs?b?h?	w0, \[sp, 4\]
**	...
*/
int after_char (EIGHT, char x, _BitInt(7) y) { return y; }

/*
** next_after:
**	ldrs?b?	w0, \[sp, 8\]
**	...
*/
int next_after (EIGHT, char x, _BitInt(7) y, char z) { return z; }

/*
** after_short:
**	ldr(?:s?h)?	w0, \[sp, 4\]
**	...
*/
unsigned after_short (EIGHT, short x, unsigned _BitInt(13) y) { return y; }

/*
** byte_width:
**	ldrs?b	w0, \[sp, 1\]
**	...
*/
int byte_width (EIGHT, char x, _BitInt(8) y) { return y; }

/*
** half_width:
**	ldrs?h	w0, \[sp, 2\]
**	...
*/
int half_width (EIGHT, char x, _BitInt(16) y) { return y; }

/*
** bool_width:
**	ldrb	w0, \[sp, 1\]
**	...
*/
int bool_width (EIGHT, char x, unsigned _BitInt(1) y) { return y; }

void callee (long, long, long, long, long, long, long, long, char,
	     _BitInt(7), long);

/*
** store:
**	...
**	sbfx	[wx]([0-9]+), [wx][0-9]+, 0, 7
**	...
**	str	w\1, \[sp, 4\]
**	...
*/
void
store (int *p)
{
  callee (0, 0, 0, 0, 0, 0, 0, 0, 1, (_BitInt(7)) *p, 2);
}
