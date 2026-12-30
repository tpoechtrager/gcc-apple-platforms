/* { dg-options "-fno-lto -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { v4f v; double a[4]; _Atomic double d; };

double take (union u);

int
main (void)
{
  union u x = { .a = { 1, 2, 3, 4 } };
  if (take (x) != 3)
    __builtin_abort ();
  return 0;
}
