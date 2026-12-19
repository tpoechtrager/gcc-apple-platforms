
/* Threads and the pthread functions of the C library.

   The emulator has one CPU and the loader switches between the guest threads (src/loader/core/scheduler.h). It
   switches when a thread blocks or yields (the system calls below) and, for threads that spin, after a
   number of instructions. It does not switch while the PC is in this C library (every function of macho-runtime/ is in
   the section __TEXT,__emulibc, see emulibc.h). So the code below needs no atomic operations: no other
   thread runs between two of its instructions, and "check a condition, then block" cannot lose a wakeup.
   A thread blocks with emu_tblock on an address (a futex without a value); emu_twake wakes the threads
   that wait on the address.

   The types are those of Darwin: a mutex, condition, once control and rwlock start with a word with a signature,
   the rest is ours. pthread_t is the number of the thread (1 is the main thread). */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#define MAXT 64 /* threads at a time */
#define MAXKEYS 64
#define DEF_STACK (1 << 20)

/* System calls of the loader (sys.S, sys-arm64.S). */
extern int emu_tnew(unsigned long* block); /* start a thread: entry, fn, arg, stack size, number */
extern int emu_tblock(void* key,
                      unsigned long us); /* wait on key; 0 woken, 1 timeout; us = -1: no timeout */
extern int emu_twake(void* key, long n); /* wake n (-1: all) waiters of key; returns how many */
extern void emu_tyield(void);
extern void emu_texit(void) __attribute__((noreturn));

/* Written by the loader at every switch. */
unsigned long emu_thread_current = 1;

struct thr {
  int state; /* 0 free, 1 running, 2 finished and not yet joined */
  int detached;
  void* result;
  int err;             /* errno of the thread */
  void* keys[MAXKEYS]; /* pthread_getspecific values */
  void* sjlj;          /* head of the chain of SJLJ frames (see emu_sjlj_slot) */
};
static struct thr T[MAXT + 1] = {[1] = {.state = 1}};
#define CUR (&T[emu_thread_current])

int* emu_errno_ptr(void) {
  return &CUR->err;
}

/* The chain of registered SJLJ frames of the current thread. Apple keeps it in a pthread key
   (__PTK_LIBC_DYLD_Unwind_SjLj_Key); fake/System/pthread_machdep.h maps the access to this address. */
void** emu_sjlj_slot(void) {
  return &CUR->sjlj;
}

/* The thread-local blocks of the thread, and what _tlv_atexit has registered for it
   (macho-runtime/tls/tlv.c has the real ones). */
__attribute__((weak)) void emu_tls_free(void) {}
__attribute__((weak)) void emu_tlv_run_dtors(void) {}

/* --- keys --- */
/* Key 0 is reserved for the functions of _tlv_atexit. dyld does the same: it creates a key at process start and
   runs the list as its destructor, so the list runs in the first round, before the keys that the program (or
   emutls) creates later. _tlv_atexit sets the value of key 0 for the current thread. */
#define TLV_KEY 0
static void tlv_key_dtor(void* v) {
  (void)v;
  emu_tlv_run_dtors();
}
static int key_used[MAXKEYS] = {[TLV_KEY] = 1};
static void (*key_dtor[MAXKEYS])(void*) = {[TLV_KEY] = tlv_key_dtor};
typedef unsigned long key_t_;

int pthread_key_create(key_t_* key, void (*dtor)(void*)) {
  int i;

  for (i = TLV_KEY + 1; i < MAXKEYS; i++)
    if (!key_used[i]) {
      key_used[i] = 1;
      key_dtor[i] = dtor;

      for (int t = 1; t <= MAXT; t++)
        T[t].keys[i] = NULL;
      *key = i;
      return 0;
    }
  return EAGAIN;
}

int pthread_key_delete(key_t_ key) {
  if (key == TLV_KEY || key >= MAXKEYS || !key_used[key])
    return EINVAL;
  key_used[key] = 0;
  return 0;
}

int pthread_setspecific(key_t_ key, const void* v) {
  if (key >= MAXKEYS)
    return EINVAL;
  CUR->keys[key] = (void*)v;
  return 0;
}

void* pthread_getspecific(key_t_ key) {
  return key < MAXKEYS ? CUR->keys[key] : NULL;
}

/* --- threads --- */
struct attr {
  long sig;
  size_t stack;
  int detach;
};

int pthread_attr_init(void* a) {
  struct attr* p = a;
  p->sig = 0x54544152;
  p->stack = DEF_STACK;
  p->detach = 0;
  return 0;
}

int pthread_attr_destroy(void* a) {
  (void)a;
  return 0;
}

int pthread_attr_getstacksize(const void* a, size_t* s) {
  *s = ((const struct attr*)a)->stack;
  return 0;
}

int pthread_attr_setstacksize(void* a, size_t s) {
  if (s < 16384)
    return EINVAL;
  ((struct attr*)a)->stack = s;
  return 0;
}

int pthread_attr_getdetachstate(const void* a, int* d) {
  *d = ((const struct attr*)a)->detach ? 2 : 1;
  return 0;
}

int pthread_attr_setdetachstate(void* a, int d) {
  if (d != 1 && d != 2)
    return EINVAL;
  ((struct attr*)a)->detach = d == 2;
  return 0;
}

int pthread_attr_setschedparam(void* a, const void* p) {
  (void)a;
  (void)p;
  return 0;
}

int pthread_attr_setscope(void* a, int s) {
  (void)a;
  (void)s;
  return 0;
}

int pthread_attr_setguardsize(void* a, size_t s) {
  (void)a;
  (void)s;
  return 0;
}

static void thread_main(void* (*fn)(void*), void* arg) {
  extern void pthread_exit(void*) __attribute__((noreturn));
  pthread_exit(fn(arg));
}

int pthread_create(unsigned long* t, const void* attr, void* (*fn)(void*), void* arg) {
  const struct attr* a = attr;
  int id, e;

  for (id = 2; id <= MAXT; id++)
    if (!T[id].state)
      break;
  if (id > MAXT)
    return EAGAIN;
  unsigned long block[5] = {(unsigned long)thread_main, (unsigned long)fn, (unsigned long)arg,
                            a && a->sig == 0x54544152 ? a->stack : DEF_STACK, id};
  T[id].state = 1;
  T[id].detached = a && a->sig == 0x54544152 && a->detach;
  T[id].result = NULL;
  T[id].err = 0;
  memset(T[id].keys, 0, sizeof T[id].keys);
  T[id].sjlj = NULL;
  e = emu_tnew(block);

  if (e) {
    T[id].state = 0;
    return e;
  }
  *t = id;
  return 0;
}

void pthread_exit(void* r) {
  int id = emu_thread_current;

  /* Destructors of the keys: up to 4 rounds, as PTHREAD_DESTRUCTOR_ITERATIONS is 4 on Darwin.
     As in Apple's libpthread (_pthread_tsd_cleanup_key), the value of every key is set to NULL
     before its destructor runs, also for a key without a destructor. */
  for (int round = 0; round < 4; round++) {
    int again = 0;

    for (int i = 0; i < MAXKEYS; i++)
      if (key_used[i] && T[id].keys[i]) {
        void* v = T[id].keys[i];
        T[id].keys[i] = NULL;
        if (key_dtor[i]) {
          key_dtor[i](v);
          again = 1;
        }
      }
    if (!again)
      break;
  }

  emu_tls_free();
  T[id].result = r;
  T[id].state = T[id].detached ? 0 : 2;
  emu_twake(&T[id], -1);
  emu_texit();
}

int pthread_join(unsigned long t, void** r) {
  if (t < 1 || t > MAXT || !T[t].state)
    return ESRCH;
  if (t == emu_thread_current)
    return EDEADLK;
  if (T[t].detached)
    return EINVAL;
  while (T[t].state == 1)
    emu_tblock(&T[t], -1);
  if (T[t].state != 2)
    return ESRCH;
  if (r)
    *r = T[t].result;
  T[t].state = 0;
  return 0;
}

int pthread_detach(unsigned long t) {
  if (t < 1 || t > MAXT || !T[t].state)
    return ESRCH;
  if (T[t].detached)
    return EINVAL;
  if (T[t].state == 2)
    T[t].state = 0;
  else
    T[t].detached = 1;

  return 0;
}

void* pthread_self(void) {
  return (void*)emu_thread_current;
}

int pthread_equal(unsigned long a, unsigned long b) {
  return a == b;
}

int pthread_main_np(void) {
  return emu_thread_current == 1;
}

int pthread_threadid_np(unsigned long t, uint64_t* id) {
  *id = t ? t : emu_thread_current;
  return 0;
}

int sched_yield(void) {
  emu_tyield();
  return 0;
}

/* --- time --- */
extern int gettimeofday(struct timeval*, void*);

/* Microseconds from now to an absolute time of a timespec. The clock of the program is not known: gettimeofday
   starts at 0, clock_gettime (arm64) at a large value, and the deadline says which one it came from. Waits
   run on a virtual clock in the loader, so a long wait costs nothing when no thread can run. */
static unsigned long rel_us(const struct timespec* ts) {
  long long abs = (long long)ts->tv_sec * 1000000 + ts->tv_nsec / 1000, now;
  struct timeval tv;
  gettimeofday(&tv, NULL);
  now = (long long)tv.tv_sec * 1000000 + tv.tv_usec;
#if defined(__aarch64__) || defined(__x86_64__)
  struct timespec c;
  clock_gettime(0, &c);

  if (abs >= 500000LL * 1000000)
    now = (long long)c.tv_sec * 1000000 + c.tv_nsec / 1000;
#endif
  return abs > now ? (unsigned long)(abs - now) : 0;
}

static void sleep_us(unsigned long long us) {
  static int key;
  unsigned long u = us > 0x7ffffff0UL ? 0x7ffffff0UL : (unsigned long)us;
  emu_tblock(&key, u);
}

int usleep(unsigned us) {
  sleep_us(us);
  return 0;
}

unsigned sleep(unsigned s) {
  sleep_us(s * 1000000ULL);
  return 0;
}

int nanosleep(const struct timespec* req, struct timespec* rem) {
  if (req->tv_sec < 0 || req->tv_nsec < 0 || req->tv_nsec >= 1000000000) {
    errno = EINVAL;
    return -1;
  }

  if (!req->tv_sec && !req->tv_nsec)
    emu_tyield();
  else
    sleep_us(req->tv_sec * 1000000ULL + (req->tv_nsec + 999) / 1000);
  if (rem)
    rem->tv_sec = rem->tv_nsec = 0;

  return 0;
}

/* --- mutexes --- */
struct mtx {
  long sig;
  int owner, count, type, waiters;
}; /* type: 0 normal, 1 errorcheck, 2 recursive */

struct mattr {
  long sig;
  int type;
};

#define SIG_MUTEX 0x32AAABA7
#define SIG_ERRORCHECK 0x32AAABA1
#define SIG_RECURSIVE 0x32AAABA2

int pthread_mutexattr_init(void* a) {
  ((struct mattr*)a)->sig = 0x4D555458;
  ((struct mattr*)a)->type = 0;
  return 0;
}

int pthread_mutexattr_destroy(void* a) {
  (void)a;
  return 0;
}

int pthread_mutexattr_settype(void* a, int t) {
  /* Darwin: PTHREAD_MUTEX_NORMAL 0, ERRORCHECK 1, RECURSIVE 2. */
  if (t < 0 || t > 2)
    return EINVAL;
  ((struct mattr*)a)->type = t;
  return 0;
}

int pthread_mutexattr_gettype(const void* a, int* t) {
  *t = ((const struct mattr*)a)->type;
  return 0;
}

int pthread_mutexattr_setpshared(void* a, int s) {
  (void)a;
  (void)s;
  return 0;
}

int pthread_mutexattr_setprotocol(void* a, int s) {
  (void)a;
  (void)s;
  return 0;
}

int pthread_mutex_init(void* m, const void* attr) {
  struct mtx* p = m;
  p->sig = SIG_MUTEX;
  p->owner = p->count = p->waiters = 0;
  p->type = attr ? ((const struct mattr*)attr)->type : 0;
  return 0;
}

int pthread_mutex_destroy(void* m) {
  ((struct mtx*)m)->sig = 0;
  return 0;
}

static struct mtx* mprep(void* m) {
  struct mtx* p = m;

  if (p->sig == SIG_ERRORCHECK || p->sig == SIG_RECURSIVE) /* a static initializer of that type */
  {
    p->type = p->sig == SIG_RECURSIVE ? 2 : 1;
    p->sig = SIG_MUTEX;
    p->owner = p->count = p->waiters = 0;
  }

  return p;
}

int pthread_mutex_trylock(void* m) {
  struct mtx* p = mprep(m);
  int me = emu_thread_current;

  if (!p->owner) {
    p->owner = me;
    p->count = 1;
    return 0;
  }

  if (p->owner == me && p->type == 2) {
    p->count++;
    return 0;
  }

  return EBUSY;
}

int pthread_mutex_lock(void* m) {
  struct mtx* p = mprep(m);
  int me = emu_thread_current;

  if (p->owner == me) {
    if (p->type == 2) {
      p->count++;
      return 0;
    }

    if (p->type == 1)
      return EDEADLK;
  }
  while (p->owner) {
    p->waiters++;
    emu_tblock(
        p, -1); /* a self-deadlock of a normal mutex ends in the deadlock report of the loader */
    p->waiters--;
  }

  p->owner = me;
  p->count = 1;
  return 0;
}

int pthread_mutex_unlock(void* m) {
  struct mtx* p = mprep(m);

  if (p->type && p->owner != (int)emu_thread_current)
    return EPERM;
  if (!p->owner)
    return p->type ? EPERM : 0;
  if (--p->count > 0)
    return 0;
  p->owner = 0;

  if (p->waiters)
    emu_twake(p, 1);
  return 0;
}

/* --- condition variables --- */
int pthread_cond_init(void* c, const void* a) {
  (void)a;
  ((long*)c)[0] = 0x3CB0B1BB;
  return 0;
}

int pthread_cond_destroy(void* c) {
  (void)c;
  return 0;
}

int pthread_cond_signal(void* c) {
  emu_twake(c, 1);
  return 0;
}

int pthread_cond_broadcast(void* c) {
  emu_twake(c, -1);
  return 0;
}

static int cond_wait(void* c, void* m, unsigned long us) {
  struct mtx* p = mprep(m);
  int count = p->count, r;

  if (p->owner != (int)emu_thread_current)
    return EPERM;
  p->owner = 0;

  if (p->waiters)
    emu_twake(p, 1);
  r = emu_tblock(c, us);

  while (p->owner) {
    p->waiters++;
    emu_tblock(p, -1);
    p->waiters--;
  }

  p->owner = emu_thread_current;
  p->count = count;
  return r ? ETIMEDOUT : 0;
}

int pthread_cond_wait(void* c, void* m) {
  return cond_wait(c, m, -1);
}

int pthread_cond_timedwait(void* c, void* m, const struct timespec* t) {
  return cond_wait(c, m, rel_us(t));
}

int pthread_cond_timedwait_relative_np(void* c, void* m, const struct timespec* t) {
  return cond_wait(c, m, t->tv_sec * 1000000UL + t->tv_nsec / 1000);
}

/* --- once --- */
struct once {
  long sig;
  int state;
}; /* 0 new, 1 running, 2 done */

int pthread_once(void* o, void (*fn)(void)) {
  struct once* p = o;

  if (p->state == 2)
    return 0;
  if (p->state == 1) {
    while (p->state == 1)
      emu_tblock(p, -1);

    return 0;
  }

  p->state = 1;
  fn();
  p->state = 2;
  emu_twake(p, -1);
  return 0;
}

/* --- read-write locks --- */
struct rw {
  long sig;
  int readers, writer, waiters;
};

int pthread_rwlock_init(void* l, const void* a) {
  struct rw* p = l;
  (void)a;
  p->sig = 0x2DA8B3B4;
  p->readers = p->writer = p->waiters = 0;
  return 0;
}

int pthread_rwlock_destroy(void* l) {
  (void)l;
  return 0;
}

int pthread_rwlock_tryrdlock(void* l) {
  struct rw* p = l;

  if (p->writer)
    return EBUSY;
  p->readers++;
  return 0;
}

int pthread_rwlock_trywrlock(void* l) {
  struct rw* p = l;

  if (p->writer || p->readers)
    return EBUSY;
  p->writer = emu_thread_current;
  return 0;
}

int pthread_rwlock_rdlock(void* l) {
  struct rw* p = l;

  while (p->writer)
    emu_tblock(p, -1);
  p->readers++;
  return 0;
}

int pthread_rwlock_wrlock(void* l) {
  struct rw* p = l;

  while (p->writer || p->readers)
    emu_tblock(p, -1);
  p->writer = emu_thread_current;
  return 0;
}

int pthread_rwlock_unlock(void* l) {
  struct rw* p = l;

  if (p->writer)
    p->writer = 0;
  else if (p->readers)
    p->readers--;
  else
    return EPERM;
  if (!p->writer && !p->readers)
    emu_twake(p, -1);

  return 0;
}

/* --- __ulock and os_sync (libc++ waits and wakes with these) --- */
static int differs(const void* a, uint64_t v, size_t size) {
  switch (size) {
    case 8:
      return *(const uint64_t*)a != v;
    case 2:
      return *(const uint16_t*)a != (uint16_t)v;
    case 1:
      return *(const uint8_t*)a != (uint8_t)v;
    default:
      return *(const uint32_t*)a != (uint32_t)v;
  }
}

int __ulock_wait(unsigned op, void* addr, unsigned long long v, unsigned t) {
  if (differs(addr, v, (op & 0xff) == 5 ? 8 : 4))
    return 0;

  return emu_tblock(addr, t ? t : -1) ? -ETIMEDOUT : 0;
}

int __ulock_wake(unsigned op, void* addr, unsigned long long v) {
  (void)v;
  return emu_twake(addr, op & 0x100 ? -1 : 1) ? 0 : -ENOENT;
}

int os_sync_wait_on_address(void* a, unsigned long long v, size_t s, unsigned long f) {
  (void)f;

  if (!differs(a, v, s))
    emu_tblock(a, -1);
  return 0;
}

int os_sync_wait_on_address_with_timeout(void* a, unsigned long long v, size_t s, unsigned long f,
                                         unsigned c, unsigned long long ns) {
  (void)f;
  (void)c;

  if (differs(a, v, s))
    return 0;
  if (emu_tblock(a, ns / 1000 > 0x7ffffff0ULL ? 0x7ffffff0UL : (unsigned long)(ns / 1000))) {
    errno = ETIMEDOUT;
    return -1;
  }

  return 0;
}

int os_sync_wake_by_address_any(void* a, size_t s, unsigned long f) {
  (void)s;
  (void)f;

  if (emu_twake(a, 1))
    return 0;
  errno = ENOENT;
  return -1;
}

int os_sync_wake_by_address_all(void* a, size_t s, unsigned long f) {
  (void)s;
  (void)f;

  if (emu_twake(a, -1))
    return 0;
  errno = ENOENT;
  return -1;
}
