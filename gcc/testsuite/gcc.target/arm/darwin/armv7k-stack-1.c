/* Test that the stack of armv7k is aligned to 16 bytes.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -O2" } */

void g (int *);

/* Two saved registers and a word of locals make 12 bytes: the frame has
   4 bytes more.  */
void
f (void)
{
  int x;
  g (&x);
}

/* The total of the registers pushed and of the stack adjustment is a
   multiple of 16.  */
/* { dg-final { scan-assembler "push\t\\{r7, lr\\}" } } */
/* { dg-final { scan-assembler "sub\tsp, sp, #(24|8)" } } */
