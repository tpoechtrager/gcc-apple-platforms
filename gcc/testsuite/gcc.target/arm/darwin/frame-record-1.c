/* Test the prologue and epilogue of a function with a frame record: r7 points
   to the saved r7, which is next to the return address.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -fomit-frame-pointer" } */

extern void g (void);

void small (void)
{
  g ();
  __asm__ volatile ("");
}

void large (void)
{
  __asm__ volatile ("" : : : "r4", "r6", "r8", "r11");
  g ();
  __asm__ volatile ("");
}

int leaf (int x)
{
  return x + 1;
}

void sibling (void)
{
  g ();
}

void *caller (void)
{
  return __builtin_return_address (1);
}

/* { dg-final { scan-assembler "_small:\n(\t@\[^\n\]*\n)*\tpush\t{r7, lr}\n\tadd\tr7, sp, #0\n\tbl\t_g\n(\t@\[^\n\]*\n)*\tpop\t{r7, pc}" } } */
/* { dg-final { scan-assembler "\tpush\t{r4, r6, r7, lr}\n\tadd\tr7, sp, #8\n\tpush\t{r8, fp}\n\tbl\t_g\n\tsub\tsp, r7, #16\n(\t@\[^\n\]*\n)*\tpop\t{r8, fp}\n\tpop\t{r4, r6, r7, pc}" } } */
/* { dg-final { scan-assembler "_leaf:\n(\t@\[^\n\]*\n)*\tadd\tr0, r0, #1\n\tbx\tlr" } } */
/* { dg-final { scan-assembler "_sibling:\n(\t@\[^\n\]*\n)*\tb\t_g" } } */
/* { dg-final { scan-assembler "ldr\tr\[0-9\]+, \\\[r7\\\]\n\tldr\tr0, \\\[r\[0-9\]+, #4\\\]" } } */
