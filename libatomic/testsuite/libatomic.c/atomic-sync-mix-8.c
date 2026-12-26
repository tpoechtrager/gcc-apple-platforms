/* A lock of libatomic must not stand in for the atomic instructions that
   other code uses on the same aligned 8-byte object, as the __sync
   functions of libgcc and the code of Clang do on 32-bit Arm Darwin.  */
/* { dg-do run { target { sync_long_long_runtime || { arm*-*-darwin* } } } } */
/* { dg-require-effective-target pthread } */
/* { dg-additional-options "-pthread" } */

#include <pthread.h>
#include <stdlib.h>

#define N 1000000

unsigned long long v __attribute__ ((aligned (8)));

static void *
atomic (void *arg)
{
  unsigned long long *volatile p = &v;
  for (int i = 0; i < N; i++)
    __atomic_fetch_add (p, 0x100000001ULL, __ATOMIC_SEQ_CST);
  return arg;
}

static void *
sync (void *arg)
{
  for (int i = 0; i < N; i++)
    __sync_fetch_and_add (&v, 0x100000001ULL);
  return arg;
}

int
main (void)
{
  pthread_t a, b;

  if (pthread_create (&a, NULL, atomic, NULL)
      || pthread_create (&b, NULL, sync, NULL))
    abort ();
  pthread_join (a, NULL);
  pthread_join (b, NULL);

  if (v != 2 * N * 0x100000001ULL)
    abort ();
  return 0;
}
