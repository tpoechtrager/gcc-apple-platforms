/* Four threads increment a counter with a mutex (a read-modify-write that a switch could break), plus a
   trylock check. Exit 0 when the total is right. */
#include <pthread.h>
#include <stdio.h>
#define N 4
#define ROUNDS 20000
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static volatile long counter;
static void *work(void *arg)
{
  (void) arg;
  for (int i = 0; i < ROUNDS; i++)
    {
      pthread_mutex_lock(&m);
      long v = counter;
      if ((i & 255) == 0) sched_yield();   /* a switch inside the critical section */
      counter = v + 1;
      pthread_mutex_unlock(&m);
    }
  return 0;
}
int main(void)
{
  pthread_t t[N];
  for (int i = 0; i < N; i++)
    if (pthread_create(&t[i], 0, work, 0)) { puts("create failed"); return 1; }
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
  printf("counter %ld\n", counter);
  if (pthread_mutex_trylock(&m) != 0) return 2;
  if (pthread_mutex_trylock(&m) == 0) return 3;
  pthread_mutex_unlock(&m);
  return counter == (long) N * ROUNDS ? 0 : 4;
}
