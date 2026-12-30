/* A union of 48 bytes with a 16-byte vector and a wider array is passed in a
   zmm register, as Clang does.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx512f -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { float a[10]; v4f v; };

_Static_assert (sizeof (union u) == 48, "");

extern union u g;
void callee (union u);

void
caller (void)
{
  callee (g);
}

union u
give (void)
{
  return g;
}

/* { dg-final { scan-assembler-times {vmov[a-z0-9]+\t[^\n]*, %zmm0} 2 } } */
