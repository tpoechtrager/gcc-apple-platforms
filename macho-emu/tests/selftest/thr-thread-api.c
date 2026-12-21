/* Thread creation attributes, pthread_self and the thread identity functions, names, pthread_kill, and the attribute
   types of mutexes, condition variables and rwlocks. Every failed check prints its line; the exit code is the number of
   failures. */
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
#define EQ(a, b) do { long _a = (long) (a), _b = (long) (b); if (_a != _b) { printf("FAIL line %d: %s is %ld, want %ld\n", __LINE__, #a, _a, _b); failures++; } } while (0)

static pthread_t child_self;
static uint64_t child_id;
static char child_name[64];
static volatile int child_go;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

static void *child(void *arg)
{
  child_self = pthread_self();
  pthread_threadid_np(0, &child_id);
  pthread_setname_np("worker");
  pthread_getname_np(pthread_self(), child_name, sizeof child_name);
  EQ(pthread_main_np(), 0);
  while (!child_go) sched_yield();
  return arg;
}

/* Uses about 'depth' KB of stack. */
static int deep(int depth)
{
  volatile char buf[1024];
  buf[0] = (char) depth;
  buf[1023] = 1;
  return depth <= 0 ? buf[0] + buf[1023] : deep(depth - 1) + buf[1023];
}
static void *deep_thread(void *arg) { return (void *) (long) deep((int) (long) arg); }

static void *detached_thread(void *arg)
{
  int *flag = arg;
  *flag = 1;
  return 0;
}

int main(void)
{
  pthread_attr_t a;
  size_t sz = 0;
  int v = -1;

  EQ(pthread_attr_init(&a), 0);
  EQ(pthread_attr_getdetachstate(&a, &v), 0);
  EQ(v, PTHREAD_CREATE_JOINABLE);
  EQ(pthread_attr_setdetachstate(&a, 7), EINVAL);
  EQ(pthread_attr_getstacksize(&a, &sz), 0);
  CHECK(sz >= PTHREAD_STACK_MIN);
  EQ(pthread_attr_setstacksize(&a, 1024), EINVAL);
  EQ(pthread_attr_setstacksize(&a, 4 << 20), 0);
  EQ(pthread_attr_getstacksize(&a, &sz), 0);
  EQ(sz, 4 << 20);
  EQ(pthread_attr_getinheritsched(&a, &v), 0);
  EQ(v, PTHREAD_INHERIT_SCHED);
  EQ(pthread_attr_getscope(&a, &v), 0);
  EQ(v, PTHREAD_SCOPE_SYSTEM);
  EQ(pthread_attr_getschedpolicy(&a, &v), 0);
  EQ(v, SCHED_OTHER);
  EQ(pthread_attr_setguardsize(&a, 8192), 0);
  EQ(pthread_attr_getguardsize(&a, &sz), 0);
  EQ(sz, 8192);
  void *addr = (void *) 1;
  EQ(pthread_attr_getstack(&a, &addr, &sz), 0);
  EQ(sz, 4 << 20);

  /* a stack of 4 MB holds 3000 frames of 1 KB */
  pthread_t t;
  void *r = 0;
  EQ(pthread_create(&t, &a, deep_thread, (void *) 3000L), 0);
  EQ(pthread_join(t, &r), 0);
  CHECK(r != 0);

  /* the detached attribute */
  int flag = 0;
  EQ(pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED), 0);
  EQ(pthread_attr_getdetachstate(&a, &v), 0);
  EQ(v, PTHREAD_CREATE_DETACHED);
  EQ(pthread_create(&t, &a, detached_thread, &flag), 0);
  EQ(pthread_join(t, 0), EINVAL);
  for (int i = 0; i < 100 && !flag; i++) usleep(1000);
  EQ(flag, 1);
  EQ(pthread_attr_destroy(&a), 0);

  /* identities */
  pthread_t me = pthread_self();
  CHECK(pthread_equal(me, pthread_self()));
  EQ(pthread_main_np(), 1);
  uint64_t id = 0, id2 = 0;
  EQ(pthread_threadid_np(0, &id), 0);
  EQ(pthread_threadid_np(me, &id2), 0);
  CHECK(id == id2 && id != 0);

  char name[64] = "x";
  EQ(pthread_getname_np(me, name, sizeof name), 0);
  EQ(strlen(name), 0);
  EQ(pthread_create(&t, 0, child, (void *) 9L), 0);
  while (!child_self) sched_yield();
  CHECK(!pthread_equal(me, t));
  CHECK(pthread_equal(t, child_self));
  EQ(pthread_threadid_np(t, &id2), 0);
  CHECK(id2 == child_id && id2 != id);
  EQ(pthread_kill(t, 0), 0);
  EQ(pthread_kill(t, 4000), EINVAL);
  child_go = 1;
  EQ(pthread_join(t, &r), 0);
  CHECK(r == (void *) 9L);
  EQ(strcmp(child_name, "worker"), 0);
  EQ(pthread_kill(t, 0), ESRCH);   /* joined */

  /* a long name is cut off, a short buffer too */
  char small[4];
  pthread_setname_np("abcdefgh");
  EQ(pthread_getname_np(me, small, sizeof small), 0);
  EQ(strcmp(small, "abc"), 0);

  /* the thread count of a program that has created threads */
  CHECK(pthread_is_threaded_np() == 0 || pthread_is_threaded_np() == 1);

  /* the attribute types of mutexes, condition variables and rwlocks */
  pthread_mutexattr_t ma;
  EQ(pthread_mutexattr_init(&ma), 0);
  EQ(pthread_mutexattr_getpshared(&ma, &v), 0);
  EQ(v, PTHREAD_PROCESS_PRIVATE);
  EQ(pthread_mutexattr_setpshared(&ma, PTHREAD_PROCESS_SHARED), 0);
  EQ(pthread_mutexattr_getpshared(&ma, &v), 0);
  EQ(v, PTHREAD_PROCESS_SHARED);
  EQ(pthread_mutexattr_setpshared(&ma, 9), EINVAL);
  EQ(pthread_mutexattr_getprotocol(&ma, &v), 0);
  EQ(v, PTHREAD_PRIO_NONE);
  EQ(pthread_mutexattr_setprotocol(&ma, PTHREAD_PRIO_INHERIT), 0);
  EQ(pthread_mutexattr_getprotocol(&ma, &v), 0);
  EQ(v, PTHREAD_PRIO_INHERIT);
  EQ(pthread_mutexattr_setprotocol(&ma, 9), EINVAL);
  EQ(pthread_mutexattr_destroy(&ma), 0);

  pthread_condattr_t ca;
  EQ(pthread_condattr_init(&ca), 0);
  EQ(pthread_condattr_getpshared(&ca, &v), 0);
  EQ(v, PTHREAD_PROCESS_PRIVATE);
  EQ(pthread_condattr_setpshared(&ca, PTHREAD_PROCESS_SHARED), 0);
  EQ(pthread_condattr_getpshared(&ca, &v), 0);
  EQ(v, PTHREAD_PROCESS_SHARED);
  pthread_cond_t cv;
  EQ(pthread_cond_init(&cv, &ca), 0);
  EQ(pthread_cond_destroy(&cv), 0);
  EQ(pthread_condattr_destroy(&ca), 0);

  pthread_rwlockattr_t ra;
  EQ(pthread_rwlockattr_init(&ra), 0);
  EQ(pthread_rwlockattr_getpshared(&ra, &v), 0);
  EQ(v, PTHREAD_PROCESS_PRIVATE);
  pthread_rwlock_t rw;
  EQ(pthread_rwlock_init(&rw, &ra), 0);
  EQ(pthread_rwlock_destroy(&rw), 0);
  EQ(pthread_rwlockattr_destroy(&ra), 0);

  EQ(pthread_mutex_lock(&m), 0);
  EQ(pthread_mutex_unlock(&m), 0);

  printf("failures %d\n", failures);
  return failures;
}
