/* Test that the sections of the object are Mach-O sections: string literals
   and constants are output without an internal error, in the sections
   that Darwin uses.  */
/* { dg-do compile } */
/* { dg-options "-O2 -static -marm" } */

const char *f (void)
{
  return "text";
}

const int tab[3] = { 1, 2, 3 };
int g (int i)
{
  return tab[i];
}

/* { dg-final { scan-assembler "\\.cstring" } } */
/* { dg-final { scan-assembler-not "\\.rodata|\\.ARM\\.|\\.section\[ \t\]+\\.text|%progbits" } } */
