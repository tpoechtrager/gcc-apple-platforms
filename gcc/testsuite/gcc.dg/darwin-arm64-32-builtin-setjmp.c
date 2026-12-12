/* { dg-do run { target { arm64_32-*-darwin* aarch64_32-*-darwin* } } } */
/* { dg-options "-O2" } */

static struct
{
  void *buf[5];
  volatile unsigned int guard;
} state = { { 0 }, 0x12345678 };

static void __attribute__((noipa, noreturn))
jump (void)
{
  __builtin_longjmp (state.buf, 1);
}

int
main (void)
{
  if (__builtin_setjmp (state.buf) == 0)
    {
      if (state.guard != 0x12345678)
        __builtin_abort ();
      jump ();
    }

  if (state.guard != 0x12345678)
    __builtin_abort ();
  return 0;
}
