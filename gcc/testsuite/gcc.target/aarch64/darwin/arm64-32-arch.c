/* Test -arch arm64_32, which the arm64 and the arm64_32 compiler accept.  */
/* { dg-do compile } */
/* { dg-options "-arch arm64_32" } */

#if !defined (__ILP32__) || !defined (__ARM64_ARCH_8_32__) \
    || __ARM_ALIGN_MAX_STACK_PWR != 4
#error incorrect arm64_32 architecture macros
#endif
#ifndef __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
#error the default platform is not watchOS
#endif

_Static_assert (sizeof (void *) == 4, "pointers");

void *
identity (void *value)
{
  return value;
}

/* { dg-final { scan-assembler {[.]cfi_startproc} } } */
