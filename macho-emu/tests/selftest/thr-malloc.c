/* Many threads allocate, fill, check, reallocate and free blocks of all size classes and print lines at the same
   time. Without locks in malloc and printf, the free lists or the lines break. Each thread prints one line
   "thread N line M ok" every 100 rounds; selftest.sh checks that every line arrived whole. ROUNDS (environment)
   sets the rounds of each thread. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NT 8
#define LIVE 16
static int errors;
static int rounds = 2000;
static unsigned next(unsigned* x)
{
  *x ^= *x << 13;
  *x ^= *x >> 17;
  *x ^= *x << 5;
  return *x;
}
static int check(const unsigned char* p, size_t n, unsigned char v)
{
  return !n || (p[0] == v && p[n - 1] == v && p[n / 2] == v);
}
static void* work(void* arg)
{
  long id = (long) arg;
  unsigned x = (unsigned) id * 2654435761u + 1;
  unsigned char* blk[LIVE] = {0};
  size_t len[LIVE] = {0};
  unsigned char val[LIVE] = {0};
  for (int i = 0; i < rounds; i++)
    {
      int k = (int) (next(&x) % LIVE);
      if (blk[k])
        {
          if (!check(blk[k], len[k], val[k]))
            __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
          free(blk[k]);
        }
      unsigned r = next(&x);
      size_t n = r % 16 == 0 ? 1000 + r % 150000 : r % 3000;   /* small classes, the power of two classes, big blocks */
      blk[k] = malloc(n ? n : 1);
      if (!blk[k])
        {
          __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
          return 0;
        }
      len[k] = n;
      val[k] = (unsigned char) (id * 16 + i);
      memset(blk[k], val[k], n);
      if (r % 7 == 0 && n)   /* grow: the old contents must arrive */
        {
          size_t m = n * 2 + 5;
          unsigned char* q = realloc(blk[k], m);
          if (!q || !check(q, n, val[k]))
            __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
          else
            {
              blk[k] = q;
              len[k] = n;
              memset(q + n, val[k], m - n);
            }
        }
      if (i % 100 == 0)
        printf("thread %ld line %d ok\n", id, i / 100);
    }
  for (int k = 0; k < LIVE; k++)
    {
      if (blk[k] && !check(blk[k], len[k], val[k]))
        __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
      free(blk[k]);
    }
  return 0;
}
int main(void)
{
  pthread_t t[NT];
  if (getenv("ROUNDS"))
    rounds = atoi(getenv("ROUNDS"));
  for (long i = 0; i < NT; i++)
    if (pthread_create(&t[i], 0, work, (void*) (i + 1)))
      return 2;
  for (int i = 0; i < NT; i++)
    pthread_join(t[i], 0);
  fprintf(stderr, "errors %d\n", errors);
  return errors ? 1 : 0;
}
