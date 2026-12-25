/* The mask of the comparison of the first loop is used again by the second
   one, after the branch of the early exit.  cbranch<mode>4 wrote the
   reduction of the mask into it.  */
/* { dg-do run } */
/* { dg-require-effective-target vect_early_break_hw } */
/* { dg-options "-O3 -save-temps" } */

unsigned int e[4] __attribute__((aligned (16)));

__attribute__((noipa)) void
init (void)
{
  e[2] = 77;
}

__attribute__((noipa)) unsigned int
test (void)
{
  int any = 0;
  for (int i = 0; i < 4; i++)
    if (e[i] != 0)
      {
	any = 1;
	break;
      }
  if (!any)
    return 0;

  unsigned int n = 0;
  for (int i = 0; i < 4; i++)
    n += e[i] != 0;
  return n;
}

int
main (void)
{
  init ();
  if (test () != 1)
    __builtin_abort ();
  return 0;
}

/* { dg-final { scan-assembler {\tumaxp\t} } } */
/* { dg-final { scan-assembler-not {\tumaxp\tv([0-9]+)\.4s, v\1\.4s, v\1\.4s} } } */
