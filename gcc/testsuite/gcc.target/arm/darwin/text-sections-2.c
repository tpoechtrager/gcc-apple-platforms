/* Test that the code stays in __text.  ld64 does not make branch islands
   between sections, and the code of a big program does not fit into the
   range of a branch, so GCC must not use __text_cold, __text_startup,
   __text_hot and __text_exit.  */
/* { dg-do compile } */
/* { dg-options "-Os" } */

extern void abort (void);
extern int g (int);

int __attribute__ ((cold)) cold_fn (int x) { return g (x) + 1; }
int __attribute__ ((hot)) hot_fn (int x) { return g (x) + 2; }
void __attribute__ ((constructor)) ctor (void) { g (1); }
void __attribute__ ((destructor)) dtor (void) { g (2); }
int __attribute__ ((weak)) weak_fn (int x) { return g (x) + 3; }
static inline int __attribute__ ((cold)) inline_cold (int x) { return g (x); }

int
unlikely (int x)
{
  /* The call of abort is unlikely, as is __builtin_expect.  */
  if (__builtin_expect (x == 12345, 0))
    abort ();
  return inline_cold (x);
}

int
main (void)
{
  return cold_fn (0) + hot_fn (0) + weak_fn (0) + unlikely (1);
}

/* { dg-final { scan-assembler-not "__text_cold" } } */
/* { dg-final { scan-assembler-not "__text_startup" } } */
/* { dg-final { scan-assembler-not "__text_hot" } } */
/* { dg-final { scan-assembler-not "__text_exit" } } */
