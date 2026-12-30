/* { dg-options "-fclang-abi-compat=latest -fclang-abi-compat=4" } */

typedef __attribute__ ((vector_size (32))) double v4d;
union u { v4d v; double x; };

/* Returned through a pointer with 4, in ymm0 with latest.  */
union u __attribute__ ((noipa))
give (void)
{
  union u r = { { 1, 2, 3, 4 } };
  return r;
}
