/* armv7k passes a structure or union with a vector of more than 16 bytes by
   reference and returns it in memory, as Clang does: it is no homogeneous
   aggregate.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -O2" } */

typedef int v8i __attribute__ ((vector_size (32)));
struct s { v8i m; };
union u { v8i m; };

int
use_s (struct s a, int b)
{
  return a.m[0] + b;
}

int
use_u (union u a, int b)
{
  return a.m[0] + b;
}

struct s
ret_s (struct s *p)
{
  return *p;
}

/* The argument is the address in r0.  */
/* { dg-final { scan-assembler-times {vld1\.64\t\{d[0-9]+-d[0-9]+\}, \[r0:256\]} 2 } } */
/* The result is stored through the address in r0, the source is in r1.  */
/* { dg-final { scan-assembler {vst1\.64\t\{d[0-9]+-d[0-9]+\}, \[r0:256\]} } } */
