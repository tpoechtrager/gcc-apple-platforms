/* Test that r9 is a call-clobbered register, as it is on iOS since iOS 3.
   A function that uses it does not save it.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm" } */

void f (void)
{
  __asm__ volatile ("" : : : "r9");
}

/* { dg-final { scan-assembler-not "\\yr9\\y" } } */
