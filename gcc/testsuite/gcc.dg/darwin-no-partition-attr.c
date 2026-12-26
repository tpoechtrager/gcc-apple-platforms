/* The optimize attribute and pragma must not turn on the splitting of
   functions into hot and cold parts again.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2" } */

extern void e (int) __attribute__ ((cold));
extern void g (void);

__attribute__ ((optimize ("O2"))) void
f1 (int x)
{
  if (__builtin_expect (x == 0, 0))
    {
      e (1);
      e (2);
      e (3);
    }
  g ();
  g ();
}

#pragma GCC optimize ("O3")
void
f2 (int x)
{
  if (__builtin_expect (x == 0, 0))
    {
      e (1);
      e (2);
      e (3);
    }
  g ();
  g ();
}

/* { dg-final { scan-assembler-not {\.cold} } } */
/* { dg-final { scan-assembler-not {text_cold} } } */
