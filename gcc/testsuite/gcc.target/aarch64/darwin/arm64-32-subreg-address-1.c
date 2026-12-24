/* Combining the argument pointer into an address needs a subreg of it,
   which GCC used to answer with an internal error.  */
/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-Os" } */

struct S { double v[3]; };
struct U { struct S j[10]; };

void
foo (struct U *p, struct S l1, struct S l2, struct S l3, double f, int j)
{
  for (int i = 0; i < 3; ++i)
    p->j[j].v[i] += l3.v[i] * f;
}
