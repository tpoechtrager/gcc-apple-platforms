/* 60 threads exist at the same time (the main thread and 60 more: held by a barrier), each with its own thread-local
   variables and key values, key destructors that run for all of them, and thread creation and join in a loop
   from several threads at once. ITER (environment) is the number of rounds of each thread. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define NT 60
#define LOOPERS 4
static pthread_key_t key;
static int errors, dtors, arrived, release, iter = 5000;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER;
#if defined(__aarch64__) || defined(__x86_64__)
#define HAVE_TLS 1
static __thread long tv = 1000;
static __thread char tbuf[200];
#endif
static void dtor(void* v)
{
  __atomic_add_fetch(&dtors, v ? 1 : 0, __ATOMIC_RELAXED);
}
static void* work(void* arg)
{
  long id = (long) arg;
  pthread_setspecific(key, arg);
#ifdef HAVE_TLS
  tv += id;
  for (int i = 0; i < 200; i++)
    tbuf[i] = (char) id;
#endif
  pthread_mutex_lock(&m);
  if (++arrived == NT)
    pthread_cond_broadcast(&c);
  while (!release)
    pthread_cond_wait(&c, &m);
  pthread_mutex_unlock(&m);
  for (int i = 0; i < iter; i++)
    {
#ifdef HAVE_TLS
      tv++;
      tbuf[i % 200] = (char) id;
#endif
      if (pthread_getspecific(key) != arg)
        __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
    }
#ifdef HAVE_TLS
  if (tv != 1000 + id + iter)
    __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
  for (int i = 0; i < 200; i++)
    if (tbuf[i] != (char) id)
      __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
#endif
  return arg;
}
static void* quick(void* arg)
{
  pthread_setspecific(key, arg);
  return arg;
}
static void* looper(void* arg)
{
  for (long i = 0; i < 100; i++)
    {
      pthread_t t;
      void* r;
      if (pthread_create(&t, 0, quick, (void*) (i + 1)))
        {
          __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
          continue;
        }
      pthread_join(t, &r);
      if (r != (void*) (i + 1))
        __atomic_add_fetch(&errors, 1, __ATOMIC_RELAXED);
    }
  return arg;
}
int main(void)
{
  pthread_t t[NT], l[LOOPERS];
  if (getenv("ITER"))
    iter = atoi(getenv("ITER"));
  pthread_key_create(&key, dtor);
  for (long i = 0; i < NT; i++)
    if (pthread_create(&t[i], 0, work, (void*) (i + 1)))
      return 2;
  pthread_mutex_lock(&m);
  while (arrived < NT)
    pthread_cond_wait(&c, &m);
  release = 1;
  pthread_cond_broadcast(&c);
  pthread_mutex_unlock(&m);
  for (int i = 0; i < NT; i++)
    pthread_join(t[i], 0);
  /* looper threads: LOOPERS threads that create and join 100 short threads each (the slots are 64 at a time) */
  for (long i = 0; i < LOOPERS; i++)
    pthread_create(&l[i], 0, looper, (void*) (i + 1));
  for (int i = 0; i < LOOPERS; i++)
    pthread_join(l[i], 0);
  printf("errors %d dtors %d\n", errors, dtors);
  /* every thread that set a value ran the destructor: NT + LOOPERS * 100 + the loopers do not set one */
  return errors || dtors != NT + LOOPERS * 100 ? 1 : 0;
}
