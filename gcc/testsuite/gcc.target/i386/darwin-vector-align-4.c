/* A generic vector that is only aligned to 16 bytes is moved with unaligned
   moves in a function that uses 256-bit or 512-bit registers.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -mno-avx" } */

typedef float v32 __attribute__ ((vector_size (32)));
typedef int v64 __attribute__ ((vector_size (64)));
struct s { v32 a, b; v64 c; };

void g (void);

__attribute__ ((target ("avx"))) void
member (struct s *p)
{
  p->a += p->b;
}

__attribute__ ((target ("avx"))) v32
spill (v32 x, v32 y)
{
  v32 z = x * y;
  g ();
  return z + x;
}

__attribute__ ((target ("avx512f"))) void
wide (struct s *p)
{
  p->c += p->c;
}

__attribute__ ((target ("avx512f"), optimize ("O3"))) void
loop (float *d, float *a, int n)
{
  for (int i = 0; i < n; i++)
    d[i] += a[i];
}

/* { dg-final { scan-assembler {%ymm} } } */
/* { dg-final { scan-assembler-not {vmov(aps|apd|dqa|dqa32|dqa64)[ \t]+([^,\n]*\([^\n]*%[yz]mm|%[yz]mm[0-9]+, [^\n]*\()} } } */
