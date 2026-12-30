/* { dg-options "-fno-lto -mavx -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { v4f v; double a[4]; };

double take_lto (union u);

double __attribute__ ((noipa))
take_object (union u x)
{
  return x.a[2];
}

int
check_object (void)
{
  union u x = { .a = { 1, 2, 3, 4 } };
  return take_lto (x) == 3;
}
