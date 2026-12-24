/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */

typedef struct __attribute__((aligned(8))) { _Float16 a, b, c, d; } quad;

extern void consume (int, ...);

void
pass (quad q, int sentinel)
{
  consume (0, 7, q, sentinel);
}

int
read (int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  int first = __builtin_va_arg (ap, int);
  quad q = __builtin_va_arg (ap, quad);
  int last = __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return first + (int) q.a + (int) q.b + (int) q.c + (int) q.d + last;
}

/* The unnamed half aggregate uses its GCC object layout on both sides.  */
/* { dg-final { scan-assembler {str\s+x[0-9]+, \[sp, 8\]} } } */
/* { dg-final { scan-assembler {str\s+w[0-9]+, \[sp, 16\]} } } */
/* { dg-final { scan-assembler {and\s+(x[0-9]+, x[0-9]+, 4294967288|w[0-9]+, w[0-9]+, -8)} } } */
