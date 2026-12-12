/* A weak function must not be split into hot and cold parts.  ld64 warns
   "direct access ... to global weak symbol" for the jump from the cold part
   back into the function, because the assembler makes that jump relative to
   the weak symbol.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2" } */

extern void bar (void) __attribute__ ((cold, noreturn));

__attribute__ ((weak)) int
f (int x)
{
  if (__builtin_expect (x == 7, 0))
    bar ();
  return x + 1;
}

/* { dg-final { scan-assembler-not {\.cold} } } */
/* { dg-final { scan-assembler-not {text_cold} } } */
