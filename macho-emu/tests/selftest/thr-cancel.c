/* pthread_cancel: a cancel ends a thread at a cancellation point (a wait of a condition variable, pthread_join, sleep,
   pthread_testcancel), also when the thread is blocked there. The cleanup handlers (pthread_cleanup_push of the SDK
   header) and the key destructors run, and pthread_join returns PTHREAD_CANCELED. A thread with the cancel state
   disabled is not canceled until it enables it. Every failed check prints its line; the exit code is the number of
   failures. */
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <unistd.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
#define EQ(a, b) do { long _a = (long) (a), _b = (long) (b); if (_a != _b) { printf("FAIL line %d: %s is %ld, want %ld\n", __LINE__, #a, _a, _b); failures++; } } while (0)

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER;
static volatile int started, handler_ran, dtor_ran, after_cancel;
static pthread_key_t key;

static void dtor(void *v) { if (v) dtor_ran++; }
static void unlock_handler(void *arg) { handler_ran++; pthread_mutex_unlock(arg); }
static void count_handler(void *arg) { (*(volatile int *) arg)++; }

static void *cond_waiter(void *arg)
{
  (void) arg;
  pthread_setspecific(key, (void *) 1L);
  pthread_mutex_lock(&m);
  pthread_cleanup_push(unlock_handler, &m);
  started = 1;
  for (;;)
    pthread_cond_wait(&c, &m);   /* the predicate never holds: only the cancel ends it */
  pthread_cleanup_pop(1);
  after_cancel = 1;
  return 0;
}

static void *sleeper(void *arg)
{
  (void) arg;
  started = 1;
  sleep(100000);
  after_cancel = 1;
  return 0;
}

static void *forever(void *arg)
{
  (void) arg;
  started = 1;
  for (;;)
    usleep(1000000);
}
static void *joiner(void *arg)
{
  started = 1;
  pthread_join((pthread_t) arg, 0);
  after_cancel = 1;
  return 0;
}

static void *tester(void *arg)
{
  (void) arg;
  started = 1;
  for (;;)
    {
      sched_yield();
      pthread_testcancel();
    }
}

static volatile int ran_handler, popped;
static void *pop_thread(void *arg)
{
  (void) arg;
  pthread_cleanup_push(count_handler, &ran_handler);
  pthread_cleanup_pop(0);
  pthread_cleanup_push(count_handler, &popped);
  pthread_cleanup_pop(1);
  return (void *) 5L;
}

static volatile int phase;
static void *disabled(void *arg)
{
  int old = -1;
  (void) arg;
  EQ(pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old), 0);
  EQ(old, PTHREAD_CANCEL_ENABLE);
  started = 1;
  while (phase == 0)
    {
      usleep(1000);   /* a cancellation point, but disabled */
      pthread_testcancel();
    }
  phase = 2;
  EQ(pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, &old), 0);
  EQ(old, PTHREAD_CANCEL_DISABLE);
  pthread_testcancel();
  after_cancel = 1;
  return 0;
}

static void wait_started(void)
{
  while (!started)
    {
      usleep(1000);
      sched_yield();
    }
  usleep(5000);   /* let it reach the wait */
}

static void cancel_join(void *(*fn)(void *), void *arg)
{
  pthread_t t;
  void *r = 0;
  started = after_cancel = 0;
  EQ(pthread_create(&t, 0, fn, arg), 0);
  wait_started();
  EQ(pthread_cancel(t), 0);
  EQ(pthread_join(t, &r), 0);
  CHECK(r == PTHREAD_CANCELED);
  EQ(after_cancel, 0);
}

int main(void)
{
  pthread_t t;
  void *r;

  pthread_key_create(&key, dtor);

  cancel_join(cond_waiter, 0);
  EQ(handler_ran, 1);
  EQ(dtor_ran, 1);
  EQ(pthread_mutex_trylock(&m), 0);   /* the handler has unlocked it */
  pthread_mutex_unlock(&m);

  cancel_join(sleeper, 0);
  cancel_join(forever, 0);
  cancel_join(tester, 0);

  /* a thread blocked in pthread_join of another one that never ends (it is canceled last) */
  pthread_t victim;
  started = 0;
  pthread_create(&victim, 0, forever, 0);
  wait_started();
  cancel_join(joiner, (void *) victim);
  pthread_cancel(victim);
  pthread_join(victim, 0);

  EQ(pthread_create(&t, 0, pop_thread, 0), 0);
  EQ(pthread_join(t, &r), 0);
  CHECK(r == (void *) 5L);
  EQ(ran_handler, 0);
  EQ(popped, 1);

  /* disabled: the cancel is pending until the thread enables it */
  started = after_cancel = 0;
  pthread_create(&t, 0, disabled, 0);
  wait_started();
  EQ(pthread_cancel(t), 0);
  for (int i = 0; i < 20; i++) { usleep(1000); sched_yield(); }
  EQ(phase, 0);
  phase = 1;
  EQ(pthread_join(t, &r), 0);
  CHECK(r == PTHREAD_CANCELED);
  EQ(after_cancel, 0);

  int old;
  EQ(pthread_setcancelstate(7, &old), EINVAL);
  EQ(pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, &old), 0);
  EQ(old, PTHREAD_CANCEL_DEFERRED);
  EQ(pthread_setcanceltype(5, &old), EINVAL);

  /* the thread is gone: ESRCH */
  EQ(pthread_cancel(t), ESRCH);

  /* many races between the cancel and the start of the wait: none is lost */
  for (int i = 0; i < 100; i++)
    {
      pthread_mutex_lock(&m);
      pthread_mutex_unlock(&m);
      EQ(pthread_create(&t, 0, cond_waiter, 0), 0);
      if (i & 1) sched_yield();
      pthread_cancel(t);
      EQ(pthread_join(t, &r), 0);
      CHECK(r == PTHREAD_CANCELED);
    }
  printf("failures %d\n", failures);
  return failures;
}
