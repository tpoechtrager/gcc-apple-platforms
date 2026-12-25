/* Test that no value stays in r9 over the call of a thread-local variable.
   dyld's function that the call reaches may change r9 and r12, as the
   calling convention of Clang for the call says, and r9 is allocatable on
   Darwin.  The arguments are live over the access, so a register that the
   call does not clobber would hold one of them.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2 -march=armv7-a -mios-version-min=9.0" } */

__thread int tv;

int __attribute__ ((target ("arm")))
f_arm (int a, int b, int c, int d)
{
  return a + b * 3 + c * 5 + d * 7 + tv;
}

int __attribute__ ((target ("thumb")))
f_thumb (int a, int b, int c, int d)
{
  return a + b * 3 + c * 5 + d * 7 + tv;
}

/* { dg-final { scan-assembler-times {ldr\tip, \[r0\]\n\tblx\tip\n} 2 } } */
/* { dg-final { scan-assembler-not {\mr9\M} } } */
