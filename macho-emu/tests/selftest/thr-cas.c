/* A compare-and-swap loop from 4 threads; the total is checked. A store-exclusive that succeeds after a
   thread switch (a stale exclusive monitor) loses increments. */
#include <pthread.h>
#include <stdio.h>
#define N 4
#define ROUNDS 20000
static long counter;
static void *work(void *arg)
{
  (void) arg;
  for (int i = 0; i < ROUNDS; i++)
    {
      long old = __atomic_load_n(&counter, __ATOMIC_RELAXED);
      while (!__atomic_compare_exchange_n(&counter, &old, old + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED))
        ;
    }
  return 0;
}
int main(void)
{
  pthread_t t[N];
  for (int i = 0; i < N; i++)
    pthread_create(&t[i], 0, work, 0);
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
  printf("counter %ld\n", counter);
  return counter == (long) N * ROUNDS ? 0 : 1;
}
