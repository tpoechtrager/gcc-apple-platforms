/* Test that -arch armv6 selects the architecture armv6 with VFPv2 in ARM mode:
   the macros are those of Clang.  */
/* { dg-do compile } */
/* { dg-additional-options "-arch armv6" } */

#ifndef __ARM_ARCH_6K__
# error "__ARM_ARCH_6K__"
#endif
#if __ARM_ARCH != 6 || __ARM_ARCH_ISA_THUMB != 1 || !__ARM_ARCH_ISA_ARM
# error "__ARM_ARCH"
#endif
#if defined __thumb__ || defined __thumb2__
# error "__thumb__"
#endif
#if defined __ARM_NEON__ || defined __ARM_NEON
# error "__ARM_NEON__"
#endif
#if __ARM_FP != 12 || !defined __VFP_FP__ || defined __SOFTFP__
# error "__ARM_FP"
#endif
#if !__ARM_FEATURE_UNALIGNED || !__ARM_FEATURE_DSP || __ARM_FEATURE_LDREX != 15
# error "__ARM_FEATURE"
#endif
#if !defined __GCC_HAVE_SYNC_COMPARE_AND_SWAP_1 \
    || !defined __GCC_HAVE_SYNC_COMPARE_AND_SWAP_2 \
    || !defined __GCC_HAVE_SYNC_COMPARE_AND_SWAP_4
# error "__GCC_HAVE_SYNC_COMPARE_AND_SWAP"
#endif

int dummy;
