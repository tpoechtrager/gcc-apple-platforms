/* Test that -mcpu=swift selects the architecture armv7s, with the divide
   instruction and VFPv4 with NEON, as Clang does for swift.  */
/* { dg-do compile } */
/* { dg-additional-options "-mcpu=swift -O2" } */

#ifndef __ARM_ARCH_7S__
# error "__ARM_ARCH_7S__ is not defined"
#endif
#if !__ARM_FEATURE_IDIV || !__ARM_ARCH_EXT_IDIV__ || !__ARM_FEATURE_FMA
# error "no divide instruction or FMA"
#endif
#if !__ARM_NEON || __ARM_NEON_FP != 6 || __ARM_FP != 14
# error "not VFPv4 with NEON"
#endif

int
f (int a, int b)
{
  return a / b;
}

/* { dg-final { scan-assembler "sdiv" } } */
