/* Clang goes by the ISA of the translation unit for an aggregate, not by that
   of a target attribute: the union is passed on the stack.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mno-avx -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
typedef __attribute__ ((vector_size (32))) double v4d;
union a { v4f v; double d[4]; };
union b { v4d v; double d; };

__attribute__ ((target ("avx"))) double
take_a (union a u)
{
  return u.d[2];
}

__attribute__ ((target ("avx"))) double
take_b (union b u)
{
  return u.v[2];
}

/* { dg-final { scan-assembler-not "%ymm" } } */
