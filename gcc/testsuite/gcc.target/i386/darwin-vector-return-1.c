/* Vectors of more than 16 bytes are returned in memory, as with Clang.  */
/* { dg-do compile { target { ia32 && *-*-darwin* } } } */
/* { dg-options "-O2 -mavx" } */

typedef int v8si __attribute__ ((vector_size (32)));
typedef int v16si __attribute__ ((vector_size (64)));

v8si
f (v8si *p)
{
  return *p;
}

__attribute__ ((target ("avx512f"))) v16si
g (v16si *p)
{
  return *p;
}

/* Without AVX the return is the same, and there is nothing to warn about.  */
__attribute__ ((target ("no-avx"))) v8si
h (v8si *p)
{
  return *p;
}

/* { dg-final { scan-assembler-times "ret\t\\\$4" 3 } } */
