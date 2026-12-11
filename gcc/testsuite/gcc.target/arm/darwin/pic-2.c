/* Test that the stack protector gets at its guard through a non-lazy
   pointer.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -fstack-protector-all -arch armv7" } */

extern void use (char *);

void f (void)
{
  char b[64];
  use (b);
}

/* { dg-final { scan-assembler-times "lower16:\\(L___stack_chk_guard\\\$non_lazy_ptr-" 2 } } */
/* { dg-final { scan-assembler-times "upper16:\\(L___stack_chk_guard\\\$non_lazy_ptr-" 2 } } */
/* { dg-final { scan-assembler-not "lower16:___|lower16:\\(___" } } */
