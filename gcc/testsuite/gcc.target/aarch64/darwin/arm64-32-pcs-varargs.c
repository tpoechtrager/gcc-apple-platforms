/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */

extern void consume (int, ...);

void
pass (void *p)
{
  consume (0, 7, p);
}

int
read_second (int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  (void) __builtin_va_arg (ap, int);
  int result = __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return result;
}

/* { dg-final { scan-assembler {stp\s+w[0-9]+, w0, \[sp\]} } } */
/* { dg-final { scan-assembler {ldr\s+w0, \[(?:sp|x[0-9]+), 4\]} } } */

typedef struct { float a, b, c; } hfa;
typedef struct { char a, b, c; } small;
typedef struct { double a, b, c; } large_hfa;

extern void consume_wide (int, ...);

void
pass_wide (void *p, small s, hfa h, __int128 w)
{
  consume_wide (0, 7, p, s, h, w);
}

float
read_wide (int n, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, n);
  (void) __builtin_va_arg (ap, int);
  (void) __builtin_va_arg (ap, void *);
  (void) __builtin_va_arg (ap, small);
  hfa h = __builtin_va_arg (ap, hfa);
  __int128 w = __builtin_va_arg (ap, __int128);
  __builtin_va_end (ap);
  return h.c + (int) w;
}

large_hfa
return_large_hfa (int n, ...)
{
  return (large_hfa) { 1, 2, 3 };
}

hfa
return_hfa (int n, ...)
{
  return (hfa) { 1, 2, 3 };
}

#define EIGHT_INTS int a, int b, int c, int d, int e, int f, int g, int h

extern void consume_named (EIGHT_INTS, char, double, ...);

void
pass_named (int x)
{
  consume_named (1, 2, 3, 4, 5, 6, 7, 8, 9, 10.0, x);
}

int
read_named (EIGHT_INTS, char i, double j, ...)
{
  __builtin_va_list ap;
  __builtin_va_start (ap, j);
  int result = __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return i + result;
}

/* { dg-final { scan-assembler {str\s+w[0-9]+, \[sp, 20\]} } } */
/* { dg-final { scan-assembler {stp\s+x[0-9]+, x[0-9]+, \[sp, 32\]} } } */
/* { dg-final { scan-assembler {ldr\s+s[0-9]+, \[x[0-9]+, 20\]} } } */
/* { dg-final { scan-assembler {stp\s+x[0-9]+, x[0-9]+, \[x8\]} } } */
/* { dg-final { scan-assembler {str\s+w[0-9]+, \[sp, 4\]} } } */
