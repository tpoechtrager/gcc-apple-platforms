/* THREADS (environment, default 1) busy threads, each with WORK rounds of integer arithmetic and no system call.
   selftest.sh runs it with 1 and with 4 threads and compares the run times: real threads take about as long for
   4 as for 1. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
static long work_rounds = 150000000;
static volatile unsigned long sink[64];
static void* work(void* arg)
{
  unsigned long x = (unsigned long) arg * 2654435761ul + 1, s = 0;
  for (long i = 0; i < work_rounds; i++)
    {
      x = x * 1103515245ul + 12345;
      s += x >> 7;
    }
  sink[(long) arg] = s;
  return 0;
}
int main(void)
{
  pthread_t t[16];
  int n = getenv("THREADS") ? atoi(getenv("THREADS")) : 1;
  if (getenv("WORK"))
    work_rounds = atol(getenv("WORK"));
  for (long i = 1; i < n; i++)
    pthread_create(&t[i], 0, work, (void*) i);
  work(0);
  for (int i = 1; i < n; i++)
    pthread_join(t[i], 0);
  printf("done %d\n", n);
  return 0;
}
