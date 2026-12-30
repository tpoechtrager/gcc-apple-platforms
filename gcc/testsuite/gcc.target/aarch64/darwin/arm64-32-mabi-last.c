/* The last -mabi= wins, also for what the driver decides.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-mabi=lp64 -mabi=ilp32" } */

#if !defined (__ILP32__) || !defined (__ARM64_ARCH_8_32__)
#error incorrect arm64_32 architecture macros
#endif

int dummy;
