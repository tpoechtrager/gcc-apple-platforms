/* lto1 has to see the _Atomic of a member: the union is passed on the
   stack, as the caller that was compiled without LTO does.  */
/* { dg-lto-do run } */
/* { dg-require-effective-target avx_runtime } */
/* { dg-skip-if "x86_64 Darwin only" { ! { x86_64-*-darwin* } } } */
/* { dg-lto-options { { -O2 -flto -mavx } } } */
/* { dg-lto-additional-options "-fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
union u { v4f v; double a[4]; _Atomic double d; };

double __attribute__ ((noipa))
take (union u x)
{
  return x.a[2];
}
