/* { dg-options "-mavx -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { v4f v; double a[4]; };

double take_object (union u);
int check_object (void);

double __attribute__ ((noipa))
take_lto (union u x)
{
  return x.a[2];
}

int
check_avx_unit (void)
{
  union u x = { .a = { 1, 2, 3, 4 } };
  return take_object (x) == 3 && check_object ();
}
