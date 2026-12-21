/* Return values and blocking behavior of the mutex, condition variable, once, rwlock and key functions, as on Darwin
   (error codes from the SDK headers). Every failed check prints its line; the exit code is the number of failures. */
#include <errno.h>
#include <limits.h>
#include <os/lock.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
#define EQ(a, b) do { long _a = (long) (a), _b = (long) (b); if (_a != _b) { printf("FAIL line %d: %s is %ld, want %ld\n", __LINE__, #a, _a, _b); failures++; } } while (0)

static long now_ms(void)
{
  struct timeval tv;
  gettimeofday(&tv, 0);
  return tv.tv_sec * 1000L + tv.tv_usec / 1000;
}
static struct timespec after_ms(long ms)
{
  struct timeval tv;
  struct timespec ts;
  gettimeofday(&tv, 0);
  ts.tv_sec = tv.tv_sec + ms / 1000;
  ts.tv_nsec = tv.tv_usec * 1000L + (ms % 1000) * 1000000L;
  if (ts.tv_nsec >= 1000000000) { ts.tv_sec++; ts.tv_nsec -= 1000000000; }
  return ts;
}

/* Run fn(arg) in a thread and return its result. */
static void *in_thread(void *(*fn)(void *), void *arg)
{
  pthread_t t;
  void *r = 0;
  CHECK(pthread_create(&t, 0, fn, arg) == 0);
  CHECK(pthread_join(t, &r) == 0);
  return r;
}

static void *unlock_other(void *m) { return (void *) (long) pthread_mutex_unlock(m); }
static void *trylock_other(void *m) { return (void *) (long) pthread_mutex_trylock(m); }

static void mutexes(void)
{
  pthread_mutex_t n = PTHREAD_MUTEX_INITIALIZER;
  EQ(pthread_mutex_trylock(&n), 0);
  EQ(pthread_mutex_trylock(&n), EBUSY);
  EQ(in_thread(trylock_other, &n), EBUSY);
  EQ(pthread_mutex_destroy(&n), EBUSY);
  EQ(pthread_mutex_unlock(&n), 0);
  EQ(pthread_mutex_destroy(&n), 0);

  pthread_mutexattr_t a;
  pthread_mutex_t m;
  int type = -1;
  EQ(pthread_mutexattr_init(&a), 0);
  EQ(pthread_mutexattr_gettype(&a, &type), 0);
  EQ(type, PTHREAD_MUTEX_DEFAULT);
  EQ(pthread_mutexattr_settype(&a, 3), EINVAL);
  EQ(pthread_mutexattr_settype(&a, -1), EINVAL);
  EQ(pthread_mutexattr_settype(&a, PTHREAD_MUTEX_ERRORCHECK), 0);
  EQ(pthread_mutexattr_gettype(&a, &type), 0);
  EQ(type, PTHREAD_MUTEX_ERRORCHECK);
  EQ(pthread_mutex_init(&m, &a), 0);
  EQ(pthread_mutex_unlock(&m), EPERM);
  EQ(pthread_mutex_lock(&m), 0);
  EQ(pthread_mutex_lock(&m), EDEADLK);
  EQ(pthread_mutex_trylock(&m), EBUSY);
  EQ(in_thread(unlock_other, &m), EPERM);
  EQ(pthread_mutex_unlock(&m), 0);
  EQ(pthread_mutex_unlock(&m), EPERM);
  EQ(pthread_mutex_destroy(&m), 0);

  pthread_mutex_t ec = PTHREAD_ERRORCHECK_MUTEX_INITIALIZER;
  EQ(pthread_mutex_lock(&ec), 0);
  EQ(pthread_mutex_lock(&ec), EDEADLK);
  EQ(pthread_mutex_unlock(&ec), 0);
  EQ(pthread_mutex_unlock(&ec), EPERM);

  EQ(pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE), 0);
  EQ(pthread_mutex_init(&m, &a), 0);
  EQ(pthread_mutex_lock(&m), 0);
  EQ(pthread_mutex_lock(&m), 0);
  EQ(pthread_mutex_trylock(&m), 0);
  EQ(in_thread(trylock_other, &m), EBUSY);
  EQ(pthread_mutex_unlock(&m), 0);
  EQ(pthread_mutex_unlock(&m), 0);
  EQ(in_thread(trylock_other, &m), EBUSY);   /* still held once */
  EQ(pthread_mutex_unlock(&m), 0);
  EQ(pthread_mutex_unlock(&m), EPERM);
  EQ(in_thread(trylock_other, &m), 0);      /* the thread ended and left it locked: free it for the check below */
  pthread_mutexattr_destroy(&a);

  pthread_mutex_t rec = PTHREAD_RECURSIVE_MUTEX_INITIALIZER;
  EQ(pthread_mutex_lock(&rec), 0);
  EQ(pthread_mutex_lock(&rec), 0);
  EQ(pthread_mutex_unlock(&rec), 0);
  EQ(pthread_mutex_unlock(&rec), 0);
  EQ(pthread_mutex_unlock(&rec), EPERM);
}

/* A thread that waits for a mutex held by main: it gets it only after the unlock. */
static pthread_mutex_t held = PTHREAD_MUTEX_INITIALIZER;
static volatile int got;
static void *lock_held(void *arg)
{
  (void) arg;
  pthread_mutex_lock(&held);
  got = 1;
  pthread_mutex_unlock(&held);
  return 0;
}
static void mutex_blocks(void)
{
  pthread_t t;
  pthread_mutex_lock(&held);
  pthread_create(&t, 0, lock_held, 0);
  for (int i = 0; i < 50; i++) { usleep(1000); sched_yield(); }
  EQ(got, 0);
  pthread_mutex_unlock(&held);
  pthread_join(t, 0);
  EQ(got, 1);
}

static pthread_mutex_t cm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cc = PTHREAD_COND_INITIALIZER;
static int cflag;
static void *signaler(void *arg)
{
  usleep((long) arg * 1000);
  pthread_mutex_lock(&cm);
  cflag = 1;
  pthread_cond_signal(&cc);
  pthread_mutex_unlock(&cm);
  return 0;
}
static void conds(void)
{
  struct timespec ts;
  long t0, dt;
  int r;

  pthread_mutex_lock(&cm);
  ts = after_ms(-1000);   /* a deadline in the past times out at once */
  EQ(pthread_cond_timedwait(&cc, &cm, &ts), ETIMEDOUT);
  EQ(pthread_mutex_trylock(&cm), EBUSY);   /* the mutex is held again */

  ts = after_ms(60);
  t0 = now_ms();
  EQ(pthread_cond_timedwait(&cc, &cm, &ts), ETIMEDOUT);
  dt = now_ms() - t0;
  CHECK(dt >= 55 && dt < 1000);
  if (dt < 55 || dt >= 1000) printf("  waited %ld ms\n", dt);

  ts.tv_sec = 0; ts.tv_nsec = 40 * 1000000;
  t0 = now_ms();
  EQ(pthread_cond_timedwait_relative_np(&cc, &cm, &ts), ETIMEDOUT);
  dt = now_ms() - t0;
  CHECK(dt >= 35 && dt < 1000);

  /* signaled before the deadline: the predicate loop ends with 0 */
  pthread_t t;
  cflag = 0;
  pthread_create(&t, 0, signaler, (void *) 30L);
  ts = after_ms(5000);
  r = 0;
  while (!cflag && r != ETIMEDOUT)
    r = pthread_cond_timedwait(&cc, &cm, &ts);
  EQ(r, 0);
  EQ(cflag, 1);
  pthread_mutex_unlock(&cm);
  pthread_join(t, 0);

  /* a recursive mutex locked twice is released completely while waiting, and locked twice again afterwards */
  pthread_mutexattr_t a;
  pthread_mutex_t rm;
  pthread_mutexattr_init(&a);
  pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
  pthread_mutex_init(&rm, &a);
  pthread_mutex_lock(&rm);
  pthread_mutex_lock(&rm);
  ts = after_ms(20);
  EQ(pthread_cond_timedwait(&cc, &rm, &ts), ETIMEDOUT);
  EQ(pthread_mutex_unlock(&rm), 0);
  EQ(pthread_mutex_unlock(&rm), 0);
  EQ(pthread_mutex_unlock(&rm), EPERM);
}

static pthread_mutex_t wm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wc = PTHREAD_COND_INITIALIZER;
static int waiting, woken, go;
static void *waiter(void *arg)
{
  (void) arg;
  pthread_mutex_lock(&wm);
  waiting++;
  while (!go)
    pthread_cond_wait(&wc, &wm);
  woken++;
  pthread_mutex_unlock(&wm);
  return 0;
}
/* signal wakes at least one waiter, and a broadcast wakes all of them */
static void signal_broadcast(void)
{
  pthread_t t[5];
  for (int i = 0; i < 5; i++) pthread_create(&t[i], 0, waiter, 0);
  for (;;) {
    pthread_mutex_lock(&wm);
    int w = waiting;
    pthread_mutex_unlock(&wm);
    if (w == 5) break;
    sched_yield();
  }
  usleep(20000);
  pthread_mutex_lock(&wm);
  go = 1;
  pthread_cond_signal(&wc);
  pthread_mutex_unlock(&wm);
  for (int i = 0; i < 100; i++) { usleep(1000); sched_yield(); }
  pthread_mutex_lock(&wm);
  CHECK(woken >= 1);
  pthread_cond_broadcast(&wc);
  pthread_mutex_unlock(&wm);
  for (int i = 0; i < 5; i++) pthread_join(t[i], 0);
  EQ(woken, 5);
}

static pthread_once_t once = PTHREAD_ONCE_INIT;
static int once_runs, once_seen_bad;
static void once_fn(void) { usleep(20000); once_runs++; }
static void *once_thr(void *arg)
{
  (void) arg;
  pthread_once(&once, once_fn);
  if (once_runs != 1) once_seen_bad++;   /* returns only after the function has finished */
  return 0;
}
static void onces(void)
{
  pthread_t t[6];
  for (int i = 0; i < 6; i++) pthread_create(&t[i], 0, once_thr, 0);
  for (int i = 0; i < 6; i++) pthread_join(t[i], 0);
  EQ(once_runs, 1);
  EQ(once_seen_bad, 0);
  EQ(pthread_once(&once, once_fn), 0);
  EQ(once_runs, 1);
}

static void *rw_try(void *l)
{
  int r = pthread_rwlock_tryrdlock(l);
  if (!r) pthread_rwlock_unlock(l);
  int w = pthread_rwlock_trywrlock(l);
  if (!w) pthread_rwlock_unlock(l);
  return (void *) (long) (r * 1000 + w);
}
static void rwlocks(void)
{
  pthread_rwlock_t l;
  EQ(pthread_rwlock_init(&l, 0), 0);
  EQ(pthread_rwlock_rdlock(&l), 0);
  EQ(pthread_rwlock_rdlock(&l), 0);
  EQ(pthread_rwlock_tryrdlock(&l), 0);
  EQ(pthread_rwlock_trywrlock(&l), EBUSY);
  EQ(in_thread(rw_try, &l), EBUSY);   /* reading is free, writing is busy: 0 * 1000 + EBUSY */
  EQ(pthread_rwlock_unlock(&l), 0);
  EQ(pthread_rwlock_unlock(&l), 0);
  EQ(pthread_rwlock_unlock(&l), 0);
  EQ(pthread_rwlock_trywrlock(&l), 0);
  EQ(pthread_rwlock_tryrdlock(&l), EBUSY);
  EQ(pthread_rwlock_trywrlock(&l), EBUSY);
  EQ(in_thread(rw_try, &l), EBUSY * 1000 + EBUSY);
  EQ(pthread_rwlock_unlock(&l), 0);
  EQ(pthread_rwlock_destroy(&l), 0);
}

static int dtor_calls[PTHREAD_KEYS_MAX];
static void key_dtor(void *v) { dtor_calls[(long) v]++; }
static void *key_thread(void *arg)
{
  pthread_key_t *k = arg;
  pthread_setspecific(k[0], (void *) 1L);
  pthread_setspecific(k[1], (void *) 2L);
  return 0;
}
static void keys(void)
{
  pthread_key_t k[2];
  EQ(pthread_key_create(&k[0], key_dtor), 0);
  EQ(pthread_key_create(&k[1], key_dtor), 0);
  EQ(pthread_setspecific(k[0], (void *) 5L), 0);
  CHECK(pthread_getspecific(k[0]) == (void *) 5L);
  in_thread(key_thread, k);
  EQ(dtor_calls[1], 1);
  EQ(dtor_calls[2], 1);
  CHECK(pthread_getspecific(k[0]) == (void *) 5L);   /* main's value is untouched */
  EQ(pthread_key_delete(k[0]), 0);
  EQ(pthread_key_delete(k[0]), EINVAL);
  EQ(pthread_setspecific(k[0], (void *) 1L), EINVAL);
  pthread_key_delete(k[1]);

  /* a deleted key is reused with a NULL value */
  pthread_key_t r;
  EQ(pthread_key_create(&r, 0), 0);
  CHECK(pthread_getspecific(r) == 0);
  pthread_key_delete(r);

  /* PTHREAD_KEYS_MAX keys (some are in use by the runtime) */
  pthread_key_t many[PTHREAD_KEYS_MAX];
  int n = 0;
  while (n < PTHREAD_KEYS_MAX && pthread_key_create(&many[n], 0) == 0) n++;
  printf("keys %d\n", n);
  CHECK(n >= PTHREAD_KEYS_MAX - 8);
  for (int i = 0; i < n; i++) {
    pthread_setspecific(many[i], (void *) (long) (i + 1));
  }
  for (int i = 0; i < n; i++) CHECK(pthread_getspecific(many[i]) == (void *) (long) (i + 1));
  for (int i = 0; i < n; i++) pthread_key_delete(many[i]);
}

static os_unfair_lock ul = OS_UNFAIR_LOCK_INIT;
static long ucount;
static void *ul_thr(void *arg)
{
  (void) arg;
  for (int i = 0; i < 3000; i++) {
    os_unfair_lock_lock(&ul);
    long v = ucount;
    if ((i & 255) == 0) sched_yield();
    ucount = v + 1;
    os_unfair_lock_unlock(&ul);
  }
  return 0;
}
static void unfair(void)
{
  pthread_t t[4];
  CHECK(os_unfair_lock_trylock(&ul));
  CHECK(!os_unfair_lock_trylock(&ul));
  os_unfair_lock_unlock(&ul);
  for (int i = 0; i < 4; i++) pthread_create(&t[i], 0, ul_thr, 0);
  for (int i = 0; i < 4; i++) pthread_join(t[i], 0);
  EQ(ucount, 12000);
}

static void *ret_arg(void *a) { return a; }
static void *join_target(void *a) { usleep(10000); return a; }
static void joins(void)
{
  pthread_t t;
  void *r = 0;
  EQ(pthread_create(&t, 0, join_target, (void *) 77L), 0);
  EQ(pthread_join(t, &r), 0);
  CHECK(r == (void *) 77L);
  EQ(pthread_join(t, &r), ESRCH);   /* joined already */

  EQ(pthread_create(&t, 0, join_target, 0), 0);
  EQ(pthread_detach(t), 0);
  EQ(pthread_join(t, &r), EINVAL);
  usleep(50000);

  EQ(pthread_join(pthread_self(), &r), EDEADLK);

  EQ(pthread_create(&t, 0, ret_arg, (void *) 1L), 0);
  usleep(20000);   /* ended, not joined: joining and detaching still work */
  EQ(pthread_detach(t), 0);
}

int main(void)
{
  mutexes();
  mutex_blocks();
  conds();
  signal_broadcast();
  onces();
  rwlocks();
  keys();
  unfair();
  joins();
  printf("failures %d\n", failures);
  return failures;
}
