/* Test that the memory for a return value and the copy of a parameter have
   the alignment of their type, which is larger than that of the stack.
   Functions compiled by Clang rely on it, and so do NEON instructions.  */
/* { dg-do run } */
/* { dg-options "-O2 -static -marm -arch armv7" } */

typedef float v4sf __attribute__ ((vector_size (16)));
typedef int v8si __attribute__ ((vector_size (32)));
struct matrix { v4sf r[4]; };
struct mixed { v4sf v; int x; };

extern void abort (void);

#define NOIPA __attribute__ ((noipa))

/* The compiler must not know the alignment of P.  */
static NOIPA unsigned long
address (void *p)
{
  unsigned long a;
  __asm__ ("mov %0, %1" : "=r" (a) : "r" (p));
  return a;
}

NOIPA struct matrix
make (float f)
{
  v4sf v = { f, f + 1, f + 2, f + 3 };
  return (struct matrix) { { v, v, v, v } };
}

NOIPA v8si
make8 (int i)
{
  return (v8si) { i, 1, 2, 3, 4, 5, 6, 7 };
}

NOIPA float
by_value (int k, struct mixed b)
{
  v4sf t = b.v + b.v;
  return t[0] + b.x + k;
}

NOIPA int
by_value_address (int k, struct mixed b)
{
  return k + (address (&b) & 15) + b.x;
}

NOIPA int
vector_address (int k, v4sf v)
{
  return k + (address (&v) & 15) + (int) v[1];
}

/* The frames of the callers have different sizes, which are no multiple of
   16 bytes.  */
NOIPA float
use (int a, int b, int c, int d, int e)
{
  return make (a).r[2][1] + make8 (e)[0] + b + c + d;
}

NOIPA float
use2 (int a, int b, int c, int d, int e, int f)
{
  int x[3] = { a, b, c };
  __asm__ volatile ("" : : "r" (x) : "memory");
  return make (x[0]).r[3][0] + make8 (f)[0] + d + e;
}

NOIPA void
all (int n)
{
  struct mixed m = { { 1, 2, 3, 4 }, 5 };
  if (use (1, 2, 3, 4, 5) != 16)
    abort ();
  if (use2 (1, 2, 3, 4, 5, 6) != 16)
    abort ();
  if (by_value (n, m) != 7 + n)
    abort ();
  if (by_value_address (n, m) != 5 + n)
    abort ();
  if (vector_address (n, m.v) != 2 + n)
    abort ();
}

/* Call with every word alignment of the stack.  */
NOIPA void
shift (int n)
{
  char pad[4 * n + 1];
  __asm__ volatile ("" : : "r" (pad) : "memory");
  all (n);
}

NOIPA void
deep (int n, int a, int b, int c, int d)
{
  all (n + d);
  if (n)
    deep (n - 1, a, b, c, d);
}

int
main (void)
{
  for (int n = 0; n < 8; n++)
    {
      shift (n);
      deep (n, 0, 0, 0, 0);
    }
  return 0;
}
