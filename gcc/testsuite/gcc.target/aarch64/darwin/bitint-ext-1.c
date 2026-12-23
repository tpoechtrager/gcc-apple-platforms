/* A _BitInt that fills a byte or a half word is extended to a register in
   arguments and return values, as Clang expects.  */
/* { dg-do compile } */
/* { dg-options "-O2 -std=c23" } */
/* { dg-final { check-function-bodies "**" "" } } */

void s8 (unsigned _BitInt(8));
void s16 (_BitInt(16));

/*
** p8:
**	and	w0, w0, 255
**	b	_s8
*/
void p8 (int x) { s8 (x); }

/*
** p16:
**	sxth	w0, w0
**	b	_s16
*/
void p16 (int x) { s16 (x); }

/*
** r8:
**	sxtb	w0, w0
**	ret
*/
_BitInt(8) r8 (int x) { return x; }

/*
** r16:
**	and	w0, w0, 65535
**	ret
*/
unsigned _BitInt(16) r16 (int x) { return x; }
