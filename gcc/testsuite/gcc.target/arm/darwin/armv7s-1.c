/* Test that -arch armv7s selects the architecture armv7s: the macros are
   those of Clang, and the divide instruction is used.  */
/* { dg-do compile } */
/* { dg-additional-options "-arch armv7s -O2" } */

#ifndef __ARM_ARCH_7S__
#error "__ARM_ARCH_7S__ is not defined"
#endif
#if !__ARM_FEATURE_IDIV || !__ARM_ARCH_EXT_IDIV__ || !__ARM_FEATURE_FMA
#error "no divide instruction or FMA"
#endif
#if __ARM_ARCH != 7 || !__ARM_NEON || __ARM_NEON_FP != 6 || __ARM_FP != 14
#error "not VFPv4 with NEON"
#endif

int
f (int a, int b)
{
  return a / b;
}

/* { dg-final { scan-assembler "sdiv" } } */
