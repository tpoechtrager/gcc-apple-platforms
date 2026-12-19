/* The most threads at once (the main thread and 63 more), each with its own stack and state, then thread
   creation and join in a loop (the stacks of ended threads are reused). Threads never yield. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define MANY 63
static unsigned long sum[MANY];
static void *work(void *arg)
{
  long id = (long) arg;
  unsigned long s = id, x = id * 2654435761ul + 1;
  volatile unsigned long local[16];
  for (int i = 0; i < 16; i++)
    local[i] = x + i;
  for (int i = 0; i < 20000; i++)
    {
      x = x * 1103515245ul + 12345;
      local[i & 15] += x;
      s += local[(i + 3) & 15] ^ x;
    }
  sum[id] = s;
  return 0;
}
static void *tiny(void *arg)
{
  return arg;
}
int main(void)
{
  pthread_t t[MANY];
  static unsigned long ref[MANY];
  int bad = 0;
  for (long i = 0; i < MANY; i++)
    {
      work((void *) i);
      ref[i] = sum[i];
      sum[i] = 0;
    }
  for (long i = 0; i < MANY; i++)
    if (pthread_create(&t[i], 0, work, (void *) i))
      {
        printf("pthread_create %ld failed\n", i);
        return 1;
      }
  for (int i = 0; i < MANY; i++)
    pthread_join(t[i], 0);
  for (int i = 0; i < MANY; i++)
    if (sum[i] != ref[i])
      bad = 1;
  const char *e = getenv("ROUNDS");
  int n = e ? atoi(e) : 100;
  for (long i = 0; i < n; i++)
    {
      void *r;
      pthread_t u;
      if (pthread_create(&u, 0, tiny, (void *) i) || pthread_join(u, &r) || r != (void *) i)
        {
          printf("round %ld failed\n", i);
          bad = 1;
          break;
        }
    }
  if (!bad)
    puts("ok");
  return bad;
}
