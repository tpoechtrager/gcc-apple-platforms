// The typedef of an unnamed class gives its alignment to the class itself.
// Clang for Darwin still passes it without.
// { dg-do compile }
// { dg-options "-O2" }
// { dg-final { check-function-bodies "**" "" "" { target lp64 } } }

#include <stdarg.h>

extern "C"
{
typedef __attribute__ ((__aligned__ (8))) struct { long long x, y; } B8;
typedef struct { long long x, y; } E8 __attribute__ ((__aligned__ (8)));
typedef __attribute__ ((__aligned__ (16))) struct { long long x, y; } B16;
typedef struct { long long x, y; } E16 __attribute__ ((__aligned__ (16)));
typedef __attribute__ ((__aligned__ (32))) struct { long long x, y; } B32;
typedef struct { long long x, y; } E32 __attribute__ ((__aligned__ (32)));
typedef __attribute__ ((__aligned__ (64))) struct { long long x, y; } B64;
typedef struct { long long x, y; } E64 __attribute__ ((__aligned__ (64)));

void h (int, int, int, int, int, int, int, int, int, void *);
void hB8 (int, int, int, int, int, int, int, int, int, B8, int);
void vB8 (int, ...);
void kB8 (int, B8, int);
void hB16 (int, int, int, int, int, int, int, int, int, B16, int);
void vB16 (int, ...);
void kB16 (int, B16, int);
void hB32 (int, int, int, int, int, int, int, int, int, B32, int);
void vB32 (int, ...);
void kB32 (int, B32, int);
void hB64 (int, int, int, int, int, int, int, int, int, B64, int);
void vB64 (int, ...);
void kB64 (int, B64, int);
void hE8 (int, int, int, int, int, int, int, int, int, E8, int);
void vE8 (int, ...);
void kE8 (int, E8, int);
void hE16 (int, int, int, int, int, int, int, int, int, E16, int);
void vE16 (int, ...);
void kE16 (int, E16, int);
void hE32 (int, int, int, int, int, int, int, int, int, E32, int);
void vE32 (int, ...);
void kE32 (int, E32, int);
void hE64 (int, int, int, int, int, int, int, int, int, E64, int);
void vE64 (int, ...);
void kE64 (int, E64, int);

/*
** callee_xB8:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xB8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B8 x, int p)
{
  return x.y;
}

/*
** callee_pB8:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pB8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B8 x, int p)
{
  return p;
}

/*
** callerB8:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hB8
**	...
*/
void
callerB8 (B8 *t)
{
  hB8 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerB8:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vB8
**	...
*/
void
var_callerB8 (B8 *t)
{
  vB8 (1, 2, *t);
}

/*
** var_calleeB8:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeB8 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  B8 x = va_arg (ap, B8);
  va_end (ap);
  return x.y;
}

/*
** regB8:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regB8 (int a, B8 x, int p)
{
  return p;
}

/*
** reg_callerB8:
**	...
**	mov	w3, 2
**	...
**	b.?	_kB8
**	...
*/
void
reg_callerB8 (B8 *t)
{
  kB8 (1, *t, 2);
}

/*
** callee_xB16:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xB16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B16 x, int p)
{
  return x.y;
}

/*
** callee_pB16:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pB16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B16 x, int p)
{
  return p;
}

/*
** callerB16:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hB16
**	...
*/
void
callerB16 (B16 *t)
{
  hB16 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerB16:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vB16
**	...
*/
void
var_callerB16 (B16 *t)
{
  vB16 (1, 2, *t);
}

/*
** var_calleeB16:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeB16 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  B16 x = va_arg (ap, B16);
  va_end (ap);
  return x.y;
}

/*
** regB16:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regB16 (int a, B16 x, int p)
{
  return p;
}

/*
** reg_callerB16:
**	...
**	mov	w3, 2
**	...
**	b.?	_kB16
**	...
*/
void
reg_callerB16 (B16 *t)
{
  kB16 (1, *t, 2);
}

/*
** callee_xB32:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xB32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B32 x, int p)
{
  return x.y;
}

/*
** callee_pB32:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pB32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B32 x, int p)
{
  return p;
}

/*
** callerB32:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hB32
**	...
*/
void
callerB32 (B32 *t)
{
  hB32 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerB32:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vB32
**	...
*/
void
var_callerB32 (B32 *t)
{
  vB32 (1, 2, *t);
}

/*
** var_calleeB32:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeB32 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  B32 x = va_arg (ap, B32);
  va_end (ap);
  return x.y;
}

/*
** regB32:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regB32 (int a, B32 x, int p)
{
  return p;
}

/*
** reg_callerB32:
**	...
**	mov	w3, 2
**	...
**	b.?	_kB32
**	...
*/
void
reg_callerB32 (B32 *t)
{
  kB32 (1, *t, 2);
}

/*
** callee_xB64:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xB64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B64 x, int p)
{
  return x.y;
}

/*
** callee_pB64:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pB64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, B64 x, int p)
{
  return p;
}

/*
** callerB64:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hB64
**	...
*/
void
callerB64 (B64 *t)
{
  hB64 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerB64:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vB64
**	...
*/
void
var_callerB64 (B64 *t)
{
  vB64 (1, 2, *t);
}

/*
** var_calleeB64:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeB64 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  B64 x = va_arg (ap, B64);
  va_end (ap);
  return x.y;
}

/*
** regB64:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regB64 (int a, B64 x, int p)
{
  return p;
}

/*
** reg_callerB64:
**	...
**	mov	w3, 2
**	...
**	b.?	_kB64
**	...
*/
void
reg_callerB64 (B64 *t)
{
  kB64 (1, *t, 2);
}

/*
** callee_xE8:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xE8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E8 x, int p)
{
  return x.y;
}

/*
** callee_pE8:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pE8 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E8 x, int p)
{
  return p;
}

/*
** callerE8:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hE8
**	...
*/
void
callerE8 (E8 *t)
{
  hE8 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerE8:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vE8
**	...
*/
void
var_callerE8 (E8 *t)
{
  vE8 (1, 2, *t);
}

/*
** var_calleeE8:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeE8 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  E8 x = va_arg (ap, E8);
  va_end (ap);
  return x.y;
}

/*
** regE8:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regE8 (int a, E8 x, int p)
{
  return p;
}

/*
** reg_callerE8:
**	...
**	mov	w3, 2
**	...
**	b.?	_kE8
**	...
*/
void
reg_callerE8 (E8 *t)
{
  kE8 (1, *t, 2);
}

/*
** callee_xE16:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xE16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E16 x, int p)
{
  return x.y;
}

/*
** callee_pE16:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pE16 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E16 x, int p)
{
  return p;
}

/*
** callerE16:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hE16
**	...
*/
void
callerE16 (E16 *t)
{
  hE16 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerE16:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vE16
**	...
*/
void
var_callerE16 (E16 *t)
{
  vE16 (1, 2, *t);
}

/*
** var_calleeE16:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeE16 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  E16 x = va_arg (ap, E16);
  va_end (ap);
  return x.y;
}

/*
** regE16:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regE16 (int a, E16 x, int p)
{
  return p;
}

/*
** reg_callerE16:
**	...
**	mov	w3, 2
**	...
**	b.?	_kE16
**	...
*/
void
reg_callerE16 (E16 *t)
{
  kE16 (1, *t, 2);
}

/*
** callee_xE32:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xE32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E32 x, int p)
{
  return x.y;
}

/*
** callee_pE32:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pE32 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E32 x, int p)
{
  return p;
}

/*
** callerE32:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hE32
**	...
*/
void
callerE32 (E32 *t)
{
  hE32 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerE32:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vE32
**	...
*/
void
var_callerE32 (E32 *t)
{
  vE32 (1, 2, *t);
}

/*
** var_calleeE32:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeE32 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  E32 x = va_arg (ap, E32);
  va_end (ap);
  return x.y;
}

/*
** regE32:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regE32 (int a, E32 x, int p)
{
  return p;
}

/*
** reg_callerE32:
**	...
**	mov	w3, 2
**	...
**	b.?	_kE32
**	...
*/
void
reg_callerE32 (E32 *t)
{
  kE32 (1, *t, 2);
}

/*
** callee_xE64:
**	ldr	x0, \[sp, 16\]
**	ret
*/
__attribute__ ((noipa)) long long
callee_xE64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E64 x, int p)
{
  return x.y;
}

/*
** callee_pE64:
**	ldr	w0, \[sp, 24\]
**	ret
*/
__attribute__ ((noipa)) int
callee_pE64 (int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, E64 x, int p)
{
  return p;
}

/*
** callerE64:
**	...
**	str	w[0-9]+, \[sp, 24\]
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	b.?	_hE64
**	...
*/
void
callerE64 (E64 *t)
{
  hE64 (1, 2, 3, 4, 5, 6, 7, 8, 9, *t, 10);
}

/*
** var_callerE64:
**	...
**	stp	x[0-9]+, x[0-9]+, \[sp, 8\]
**	...
**	bl	_vE64
**	...
*/
void
var_callerE64 (E64 *t)
{
  vE64 (1, 2, *t);
}

/*
** var_calleeE64:
**	...
**	ldr	x0, \[sp, 32\]
**	...
**	ret
*/
__attribute__ ((noipa)) long long
var_calleeE64 (int n, ...)
{
  va_list ap;
  va_start (ap, n);
  va_arg (ap, int);
  E64 x = va_arg (ap, E64);
  va_end (ap);
  return x.y;
}

/*
** regE64:
**	mov	w0, w3
**	ret
*/
__attribute__ ((noipa)) int
regE64 (int a, E64 x, int p)
{
  return p;
}

/*
** reg_callerE64:
**	...
**	mov	w3, 2
**	...
**	b.?	_kE64
**	...
*/
void
reg_callerE64 (E64 *t)
{
  kE64 (1, *t, 2);
}

}
