/* Test that armv7 compiles for Thumb-2 by default, as Clang does, and that
   the macros of Clang for Thumb-2 are defined.  */
/* { dg-do compile { target { ! armv6*-*-darwin* } } } */
/* { dg-options "-O1" } */

#ifndef __thumb__
# error "__thumb__"
#endif
#ifndef __thumb2__
# error "__thumb2__"
#endif
#ifndef __ARM_ARCH_ISA_THUMB
# error "__ARM_ARCH_ISA_THUMB"
#endif

int
f (int x)
{
  return x + 1;
}

/* { dg-final { scan-assembler "\\.code\[ \t\]+16" } } */
/* { dg-final { scan-assembler "\\.thumb_func" } } */
