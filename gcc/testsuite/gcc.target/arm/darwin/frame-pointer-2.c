/* Test that r11 is an ordinary register that a function saves, when it uses it:
   only r7 is the frame pointer.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fno-omit-frame-pointer -marm" } */

void f (void)
{
  __asm__ volatile ("" : : : "r11");
}

/* { dg-final { scan-assembler "\tpush\t\{\[^\}\]*r7" } } */
/* { dg-final { scan-assembler "\tpush\t\{\[^\}\]*\\yfp\\y|\tstr\tfp, \\\[sp, #-4\\\]!" } } */
