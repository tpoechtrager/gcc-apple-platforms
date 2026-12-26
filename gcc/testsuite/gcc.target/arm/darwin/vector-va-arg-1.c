/* va_arg reads a value back wherever it is in the arguments.  On armv7k GCC
   passed a vector of 16 bytes or more in r2 and r3, which are not aligned to
   16 bytes, after up to one other argument.  */
/* { dg-do run } */
/* { dg-options "-O2 -w" } */

#include <stdarg.h>

typedef int v2si __attribute__ ((vector_size (8)));
typedef int v4si __attribute__ ((vector_size (16)));
typedef int v8si __attribute__ ((vector_size (32)));
struct hva { v4si v[2]; };

volatile v2si c = { 1, 4 };
volatile v4si a = { 1, 2, 3, 4 };
volatile long long ll = 0x100000004LL;
volatile double d = 4;
volatile v8si b = { 1, 2, 3, 4, 5, 6, 7, 8 };

#define TEST(NAME, TYPE, FIRST, LAST)					\
  __attribute__ ((noipa)) void						\
  NAME (int n, ...)							\
  {									\
    va_list ap;								\
    va_start (ap, n);							\
    for (int i = 0; i < n; i++)						\
      if (va_arg (ap, int) != 5)					\
	__builtin_abort ();						\
    TYPE x = va_arg (ap, TYPE);						\
    if (FIRST != 1 || LAST != 4 || va_arg (ap, int) != 77)		\
      __builtin_abort ();						\
    va_end (ap);							\
  }

TEST (f2, v2si, x[0], x[1])
TEST (fl, long long, (int) (x >> 32), (int) x)
TEST (fd, double, 1, (int) x)
TEST (f4, v4si, x[0], x[3])
TEST (f8, v8si, x[0], x[3])
TEST (fh, struct hva, x.v[0][0], x.v[1][3])

struct big { int i[5]; };

/* The address of the result takes r0.  */
__attribute__ ((noipa)) struct big
fr (int n, ...)
{
  struct big r = { { 0 } };
  va_list ap;
  va_start (ap, n);
  v4si x = va_arg (ap, v4si);
  r.i[0] = x[0];
  r.i[4] = x[3];
  va_end (ap);
  return r;
}

int
main (void)
{
  struct hva h = { { a, a } };
  f2 (0, c, 77);
  f2 (1, 5, c, 77);
  f2 (3, 5, 5, 5, c, 77);
  fl (0, ll, 77);
  fl (1, 5, ll, 77);
  fl (3, 5, 5, 5, ll, 77);
  fd (0, d, 77);
  fd (1, 5, d, 77);
  fd (3, 5, 5, 5, d, 77);
  f4 (0, a, 77);
  f4 (1, 5, a, 77);
  f4 (2, 5, 5, a, 77);
  f4 (3, 5, 5, 5, a, 77);
  f8 (0, b, 77);
  f8 (1, 5, b, 77);
  f8 (2, 5, 5, b, 77);
  f8 (3, 5, 5, 5, b, 77);
  fh (0, h, 77);
  fh (1, 5, h, 77);
  fh (3, 5, 5, 5, h, 77);
  struct big r = fr (0, a);
  if (r.i[0] != 1 || r.i[4] != 4)
    __builtin_abort ();
  return 0;
}
