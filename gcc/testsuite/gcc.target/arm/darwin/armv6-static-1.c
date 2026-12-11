/* Test that -static generates code without PIC for armv6.  */
/* { dg-do compile } */
/* { dg-options "-O2 -static -arch armv6" } */

extern int e;

int f (void)
{
  return e;
}

/* { dg-final { scan-assembler-not "GOT|LPIC|movw" } } */
/* { dg-final { scan-assembler "\\.word\t_e\n" } } */
