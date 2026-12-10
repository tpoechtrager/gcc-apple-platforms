/* Test that r7 is the frame pointer in ARM mode, as it is for Clang, and that
   r11 is an ordinary register.  The SJLJ buffer of iOS holds r7.  */
/* { dg-do compile } */
/* { dg-options "-O0 -fno-omit-frame-pointer -marm" } */

extern int g (int);

int f (int x)
{
  return g (x) + 1;
}

/* { dg-final { scan-assembler "\tpush\t\{\[^\}\]*r7" } } */
/* { dg-final { scan-assembler "\tadd\tr7, sp" } } */
/* { dg-final { scan-assembler-not "\\yfp\\y|\\yr11\\y" } } */
