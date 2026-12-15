/* A spin barrier with atomics: a thread waits for the others by polling, so only the preemption by
   instruction count lets the others run. 4 threads, 30 rounds; after each round all must see the same sum. */
#include <pthread.h>
#include <stdio.h>
#define N 4
#define ROUNDS 30
static int arrived, generation;
static int total, bad;
static void barrier(void)
{
  int gen = __atomic_load_n(&generation, __ATOMIC_ACQUIRE);
  if (__atomic_add_fetch(&arrived, 1, __ATOMIC_ACQ_REL) == N)
    {
      __atomic_store_n(&arrived, 0, __ATOMIC_RELAXED);
      __atomic_add_fetch(&generation, 1, __ATOMIC_RELEASE);
    }
  else
    while (__atomic_load_n(&generation, __ATOMIC_ACQUIRE) == gen)
      ;
}
static void *work(void *arg)
{
  (void) arg;
  for (int r = 1; r <= ROUNDS; r++)
    {
      __atomic_add_fetch(&total, 1, __ATOMIC_RELAXED);
      barrier();
      if (__atomic_load_n(&total, __ATOMIC_RELAXED) != r * N)
        __atomic_add_fetch(&bad, 1, __ATOMIC_RELAXED);
      barrier();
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
  printf("total %d bad %d\n", total, bad);
  return total == N * ROUNDS && !bad ? 0 : 1;
}
