/* Test that armv7s has _Float16 in the IEEE format without an option, passes
   it as Clang does and converts it with the instructions of VFPv4, except from
   double.  */
/* { dg-do compile { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-std=gnu23 -arch armv7s -O2" } */

#if !__ARM_FP16_FORMAT_IEEE
# error "__ARM_FP16_FORMAT_IEEE"
#endif

struct s { _Float16 x; };

_Float16
second (_Float16 a, _Float16 b)
{
  return b;
}

_Float16
on_stack (int a, int b, int c, int d, _Float16 e)
{
  return e;
}

/* A structure is returned in memory.  */
struct s
make (_Float16 a)
{
  return (struct s) { a };
}

/* { dg-final { scan-assembler "mov\tr0, r1" } } */
/* { dg-final { scan-assembler "ldrh\tr0, \\\[sp\\\]" } } */
/* { dg-final { scan-assembler "strh\tr1, \\\[r0\\\]" } } */

float
to_float (_Float16 a)
{
  return a;
}

_Float16
from_float (float a)
{
  return a;
}

_Float16
from_double (double a)
{
  return a;
}

/* { dg-final { scan-assembler "vcvtb\\.f32\\.f16" } } */
/* { dg-final { scan-assembler "vcvtb\\.f16\\.f32" } } */
/* { dg-final { scan-assembler "___truncdfhf2" } } */
/* { dg-final { scan-assembler-not "___extendhfsf2|___truncsfhf2" } } */
