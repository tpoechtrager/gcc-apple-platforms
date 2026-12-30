/* The ABI of a wide union goes by the ISA of the translation unit of each
   function, also in lto1: a function with target("avx") of a unit without
   AVX agrees with its callers, and the functions of a unit with AVX agree
   with objects that were compiled without LTO.  */
/* { dg-lto-do run } */
/* { dg-require-effective-target avx_runtime } */
/* { dg-skip-if "x86_64 Darwin only" { ! { x86_64-*-darwin* } } } */
/* { dg-lto-options { { -O2 -flto -mno-avx } } } */
/* { dg-lto-additional-options "-fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { v4f v; double a[4]; };

double __attribute__ ((target ("avx"), noipa))
take_target (union u x)
{
  return x.a[2];
}

double __attribute__ ((noipa))
call_target (union u *p)
{
  return take_target (*p);
}

int check_avx_unit (void);

int
main (void)
{
  union u x = { .a = { 1, 2, 3, 4 } };
  if (call_target (&x) != 3 || !check_avx_unit ())
    __builtin_abort ();
  return 0;
}
