/* Test the names of symbols and the directives of a function.  */
/* { dg-do compile } */

int g (void)
{
  return 1;
}

static int h (void)
{
  return g ();
}

int k (void)
{
  return h ();
}

/* { dg-final { scan-assembler "\\.globl _g\n" } } */
/* { dg-final { scan-assembler "\n_g:\n" } } */
/* { dg-final { scan-assembler "\n_k:\n" } } */
/* { dg-final { scan-assembler-not "\\.globl _h" } } */
