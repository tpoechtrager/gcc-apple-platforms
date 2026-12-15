/* Producer and consumers with a condition variable and a queue of 4 entries. */
#include <pthread.h>
#include <stdio.h>
#define ITEMS 500
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER, not_full = PTHREAD_COND_INITIALIZER;
static int q[4], head, n, done;
static long sum[2];
static void *producer(void *arg)
{
  (void) arg;
  for (int i = 1; i <= ITEMS; i++)
    {
      pthread_mutex_lock(&m);
      while (n == 4)
        pthread_cond_wait(&not_full, &m);
      q[(head + n++) % 4] = i;
      pthread_cond_signal(&not_empty);
      pthread_mutex_unlock(&m);
    }
  pthread_mutex_lock(&m);
  done = 1;
  pthread_cond_broadcast(&not_empty);
  pthread_mutex_unlock(&m);
  return 0;
}
static void *consumer(void *arg)
{
  long *s = arg;
  for (;;)
    {
      pthread_mutex_lock(&m);
      while (n == 0 && !done)
        pthread_cond_wait(&not_empty, &m);
      if (n == 0)
        {
          pthread_mutex_unlock(&m);
          return 0;
        }
      *s += q[head];
      head = (head + 1) % 4;
      n--;
      pthread_cond_signal(&not_full);
      pthread_mutex_unlock(&m);
    }
}
int main(void)
{
  pthread_t p, c1, c2;
  pthread_create(&c1, 0, consumer, &sum[0]);
  pthread_create(&c2, 0, consumer, &sum[1]);
  pthread_create(&p, 0, producer, 0);
  pthread_join(p, 0);
  pthread_join(c1, 0);
  pthread_join(c2, 0);
  printf("sum %ld\n", sum[0] + sum[1]);
  return sum[0] + sum[1] == (long) ITEMS * (ITEMS + 1) / 2 ? 0 : 1;
}
