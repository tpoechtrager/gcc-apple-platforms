/* Floating point and vector registers are per thread: each thread sums a series and yields in between. */
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#define N 3
static double res[N];
static void *work(void *arg)
{
  long id = (long) arg;
  double s = 0, x = id;
  float f = (float) id;
  for (int i = 1; i <= 3000; i++)
    {
      s += x / i;
      f = f * 1.0001f + 1.0f;
      if (i % 300 == 0) sched_yield();
    }
  res[id] = s + f;
  return 0;
}
int main(void)
{
  pthread_t t[N];
  double ref[N];
  for (long id = 0; id < N; id++)
    {
      double s = 0, x = id;
      float f = (float) id;
      for (int i = 1; i <= 3000; i++) { s += x / i; f = f * 1.0001f + 1.0f; }
      ref[id] = s + f;
    }
  for (long i = 0; i < N; i++)
    pthread_create(&t[i], 0, work, (void *) i);
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
  for (int i = 0; i < N; i++)
    if (res[i] != ref[i]) { printf("thread %d: %f != %f\n", i, res[i], ref[i]); return 1; }
  puts("ok");
  return 0;
}
