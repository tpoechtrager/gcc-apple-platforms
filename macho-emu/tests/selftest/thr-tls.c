/* Thread-local variables and keys with several threads: each has its own value. */
#include <pthread.h>
#include <stdio.h>
#define N 4
#if defined(__aarch64__)
static __thread int tl = 100;
static __thread char buf[64];
#define HAVE_TLS 1
#endif
static pthread_key_t key;
static int errors;
static void *work(void *arg)
{
  long id = (long) arg;
  pthread_setspecific(key, arg);
  for (int i = 0; i < 1000; i++)
    {
#ifdef HAVE_TLS
      tl += 1;
      buf[i & 63] = (char) id;
#endif
      if (i % 100 == 0) sched_yield();
      if (pthread_getspecific(key) != arg) __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
    }
#ifdef HAVE_TLS
  if (tl != 1100 || buf[0] != (char) id || buf[63] != (char) id) __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
#endif
  return 0;
}
int main(void)
{
  pthread_t t[N];
  pthread_key_create(&key, 0);
  for (long i = 0; i < N; i++)
    pthread_create(&t[i], 0, work, (void *) (i + 1));
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
#ifdef HAVE_TLS
  if (tl != 100) errors++;   /* the main thread's own */
#endif
  printf("errors %d\n", errors);
  return errors;
}
