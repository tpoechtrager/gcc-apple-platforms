/* Increasing the alignment of the array changes how the accesses can be split
   between the analysis and the transformation of the loops.  This used to be
   an internal compiler error.  */
/* { dg-do compile } */
/* { dg-require-effective-target arm_neon_ok } */
/* { dg-options "-O2 -ftree-vectorize -fvect-cost-model=unlimited -mabi=apcs-gnu" } */
/* { dg-add-options arm_neon } */

typedef unsigned long long u64 __attribute__ ((aligned (4)));

struct S
{
  char p[48];
  u64 q, r, s;
} s[50], d[50];

void
store (void)
{
  for (unsigned long i = 0; i < 50; ++i)
    {
      s[i].q = i;
      s[i].r = 50 * i;
    }
}

void
copy (void)
{
  for (unsigned long i = 0; i < 50; ++i)
    {
      d[i].q = s[i].q;
      d[i].r = s[i].r;
    }
}
