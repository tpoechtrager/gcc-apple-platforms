/* Test that the jump buffer gets the address of the receiver with the lowest
   bit set in Thumb mode: code that GCC did not compile jumps there.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mthumb -arch armv7" } */

extern void f (void *);

int g (void)
{
  void *buf[5];
  if (__builtin_setjmp (buf))
    return 1;
  f (buf);
  return 0;
}

/* { dg-final { scan-assembler "orr\tr\[0-9\]+, r\[0-9\]+, #1" } } */
