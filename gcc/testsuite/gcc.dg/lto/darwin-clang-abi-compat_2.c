/* { dg-options "-fno-lto -fclang-abi-compat=4" } */

typedef __attribute__ ((vector_size (32))) double v4d;
union u { v4d v; double x; };

union u give (void);

int
main (void)
{
  union u r = give ();
  if (r.v[0] != 1 || r.v[3] != 4)
    __builtin_abort ();
  return 0;
}
