/* As Clang, for armv7k: a structure or union with a 32-byte vector is passed by
   reference.  The callee must keep its copy of the parameter aligned.  */
/* { dg-do run } */
/* { dg-options "-O0 -w" } */

typedef int V __attribute__ ((vector_size (32)));
typedef struct { V a; } S;
typedef union { V a; } U;
typedef struct { struct { V a[1]; } n; } N;

#ifdef __ARM_ARCH_7K__
#define CHECK(v, first)							\
  do									\
    if ((v)[0] != (first) || (v)[7] != (first) + 7			\
	|| (__UINTPTR_TYPE__) &(v) % 32)				\
      __builtin_abort ();						\
  while (0)

__attribute__ ((noipa)) void
args (S s, U u, N n, int x)
{
  CHECK (s.a, 1);
  CHECK (u.a, 11);
  CHECK (n.n.a[0], 21);
  if (x != 5)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
one (S s, int x)
{
  CHECK (s.a, 1);
  if (x != 5)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
call (int skip)
{
  volatile char pad[skip];
  pad[0] = 0;

  S s = { { 1, 2, 3, 4, 5, 6, 7, 8 } };
  U u = { { 11, 12, 13, 14, 15, 16, 17, 18 } };
  N n = { { { { 21, 22, 23, 24, 25, 26, 27, 28 } } } };

  args (s, u, n, 5);
  one (s, 5);

  /* The structure is passed as its address.  */
  void (*volatile by_address) (S *, int) = (void (*) (S *, int)) one;
  by_address (&s, 5);
}
#endif

int
main (void)
{
#ifdef __ARM_ARCH_7K__
  for (int i = 1; i <= 4; i++)
    call (8 * i);
#endif
  return 0;
}
