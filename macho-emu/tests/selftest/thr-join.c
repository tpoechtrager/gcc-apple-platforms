/* pthread_join return values, pthread_exit, detach, thread ids, key destructors. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
static int destroyed;
static pthread_key_t key;
static void dtor(void *p) { destroyed += (int) (long) p; }
static void *ret_arg(void *arg) { return (void *) ((long) arg * 2); }
static void *early(void *arg) { pthread_setspecific(key, (void *) 7); pthread_exit(arg); return 0; }
static void *detached(void *arg) { (void) arg; return 0; }
static void *check_self(void *arg)
{
  *(pthread_t *) arg = pthread_self();
  return (void *) (long) (pthread_getspecific(key) == 0 ? 11 : 99);   /* values are per thread */
}
int main(void)
{
  pthread_t t[6];
  void *r;
  pthread_key_create(&key, dtor);
  pthread_setspecific(key, (void *) 3);
  for (long i = 0; i < 6; i++)
    pthread_create(&t[i], 0, ret_arg, (void *) (i + 1));
  for (long i = 5; i >= 0; i--)        /* join in the other order */
    {
      if (pthread_join(t[i], &r) || r != (void *) ((i + 1) * 2)) { printf("join %ld: %p\n", i, r); return 1; }
    }
  if (pthread_join(t[0], &r) != ESRCH) return 2;
  pthread_create(&t[0], 0, early, (void *) 42);
  if (pthread_join(t[0], &r) || r != (void *) 42) return 3;
  if (destroyed != 7) { printf("destroyed %d\n", destroyed); return 4; }
  pthread_t self2 = 0;
  pthread_create(&t[1], 0, check_self, &self2);
  pthread_join(t[1], &r);
  if (r != (void *) 11 || !pthread_equal(self2, t[1]) || pthread_equal(self2, pthread_self())) return 5;
  pthread_attr_t at;
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&at, 65536);
  if (pthread_create(&t[2], &at, detached, 0)) return 6;
  sched_yield();
  if (pthread_join(t[2], &r) == 0) return 7;   /* detached: EINVAL or ESRCH */
  if (pthread_join(pthread_self(), &r) != EDEADLK) return 8;
  /* more threads than slots at a time are fine when they end: 200 in sequence */
  for (int i = 0; i < 200; i++)
    {
      if (pthread_create(&t[3], 0, ret_arg, (void *) 1)) { printf("create %d failed\n", i); return 9; }
      pthread_join(t[3], &r);
    }
  puts("ok");
  return 0;
}
