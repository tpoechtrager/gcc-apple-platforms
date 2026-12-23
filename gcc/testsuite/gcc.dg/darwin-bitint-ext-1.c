/* ARM Darwin passes and returns a small _BitInt extended to 32 bits, as Clang
   does.  */
/* { dg-do run { target { bitint && { aarch64*-*-darwin* arm*-*-darwin* } } } } */
/* { dg-options "-O2 -std=c23" } */

__attribute__ ((noipa)) int
whole (int x)
{
  return x;
}

__attribute__ ((noipa)) _BitInt(13)
narrow (int x)
{
  return x;
}

volatile int v = -42;
/* Bits above the value that a caller must not pass on.  */
volatile int dirty = 0x7ffe0000 | (-42 & 0x1fff);

int
main (void)
{
  int (*pass) (_BitInt(13)) = (int (*) (_BitInt(13))) whole;
  int (*ret) (int) = (int (*) (int)) narrow;

  if (pass ((_BitInt(13)) v) != -42
      || pass ((_BitInt(13)) dirty) != -42
      || ret (dirty) != -42)
    __builtin_abort ();
  return 0;
}
