/* String constants get a linker-visible label (l.str.N), wherever they go.
   With an L label, a wide string or a string with an embedded NUL in __const
   was addressed relative to the weak definition before it, and ld64 warned
   "direct access ... to global weak symbol".  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O0" } */

__attribute__ ((weak)) const int w[2] = { 1, 2 };

const __WCHAR_TYPE__ *
wide (void)
{
  return L"ab";
}

const char *
embedded_nul (void)
{
  return "ab\0cd";
}

const char *
plain (void)
{
  return "abc";
}

/* { dg-final { scan-assembler-times {\nl\.str\.[0-9]+:} 3 } } */
/* { dg-final { scan-assembler-not {\nL\.str\.[0-9]+:} } } */
