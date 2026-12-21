/* Threads and the pthread functions of the C library.

   A guest thread is a green thread (the loader switches between them on one CPU, see src/loader/core/scheduler.h)
   or, with --native, a thread of the host. Both run this code, so it uses atomic operations, and the loader
   offers the same two calls for waiting: emu_fwait(address, value, microseconds) sleeps while the word at
   address still has the value (a futex), emu_fwake(address, n) wakes waiters of an address. Nothing here
   assumes that no other thread runs between two instructions.

   The types are those of Darwin: a mutex, condition, once control and rwlock start with a word with a signature,
   the rest is ours. pthread_t is the number of the thread (1 is the main thread). */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#define MAXT 4096 /* threads at a time, the main thread included */
#define MAXKEYS 64
#define DEF_STACK (1 << 20)
#define NOTIMEOUT ((unsigned long)-1)
#define ACQ __ATOMIC_ACQUIRE
#define REL __ATOMIC_RELEASE
#define SEQ __ATOMIC_SEQ_CST

/* System calls of the loader (sys.S, sys-arm64.S). */
extern int emu_tnew(unsigned long* block); /* start a thread: entry, fn, arg, stack base, stack size, number */
extern void* mmap(void*, size_t, int, int, int, long long);
extern void* emu_map_low(void*, size_t, int, int, int, long long); /* below 4 GB, see owner[] */
extern int munmap(void*, size_t);
/* Wait while *addr == val: 0 woken, 1 timeout, 2 the word differs (no wait). us = -1: no timeout. */
extern int emu_fwait_raw(volatile void* addr, unsigned val, unsigned long us);
extern int emu_fwake_raw(volatile void* addr, long n);

/* The number of threads in emu_fwait_raw. The wake call is a system call (a trap into the loader or a signal in the
   helper), and most wake calls (those of the os_sync and __ulock functions that libc++ uses) find nobody waiting: clang
   makes about 1000 of them to compile a small file. A waiter counts itself before it looks at the word and a waker looks at
   the count after it changed the word. Both orders are sequentially consistent, so a waker that reads 0 ran before the
   waiter counted itself, and the waiter then sees the new word and does not sleep. */
static volatile int nwaiters;

int emu_fwait(volatile void* addr, unsigned val, unsigned long us) {
  int r;

  __atomic_add_fetch(&nwaiters, 1, SEQ);
  r = emu_fwait_raw(addr, val, us);
  __atomic_sub_fetch(&nwaiters, 1, SEQ);
  return r;
}

int emu_fwake(volatile void* addr, long n) { /* wake n (-1: all) waiters of addr; returns how many */
  __atomic_thread_fence(SEQ);
  if (!__atomic_load_n(&nwaiters, SEQ))
    return 0;
  return emu_fwake_raw(addr, n);
}
extern void emu_tyield(void);
/* The thread ends. The loader (or the kernel, for a host thread) sets *tid to 0 and wakes its waiters when
   the thread no longer uses its stack. */
extern void emu_texit(volatile int* tid) __attribute__((noreturn));

/* --- locks --- */
void emu_lock(volatile int* l) {
  int c = 0;

  if (__atomic_compare_exchange_n(l, &c, 1, 0, ACQ, __ATOMIC_RELAXED))
    return;
  for (int i = 0; i < 40; i++) { /* short critical sections: a spin is cheaper than a wait */
    c = 0;
    if (!*l && __atomic_compare_exchange_n(l, &c, 1, 0, ACQ, __ATOMIC_RELAXED))
      return;
  }

  c = __atomic_exchange_n(l, 2, ACQ);
  while (c) {
    emu_fwait(l, 2, NOTIMEOUT);
    c = __atomic_exchange_n(l, 2, ACQ);
  }
}

void emu_unlock(volatile int* l) {
  if (__atomic_exchange_n(l, 0, REL) == 2)
    emu_fwake(l, 1);
}

struct thr {
  int state;         /* 0 free, 1 in use (running, or finished and not yet joined or detached) */
  int detached;
  volatile int tid;  /* not 0 while the thread runs; emu_texit sets it to 0 when the stack is free */
  void* result;
  int err;             /* errno of the thread */
  void* keys[MAXKEYS]; /* pthread_getspecific values */
  void* sjlj;          /* head of the chain of SJLJ frames (see emu_sjlj_slot) */
  /* The stack of the thread (the main thread has the stack of the loader). The runtime allocates it, aligned to 64 KB,
     and keeps it for the next thread of this slot of the same size. */
  void* stack;
  unsigned long stack_size;
};
/* The slots are allocated when a thread first uses them (thr_slot), 4096 of them would be 2 MB. */
static struct thr main_thr = {.state = 1, .tid = 1};
static struct thr* T[MAXT + 1] = {[1] = &main_thr};
static int tmax = 1; /* the highest slot that has a struct */
volatile unsigned emu_threads; /* started by pthread_create and not ended; free scales the pages it keeps by it */

/* The stacks of the threads by granule: owner[address >> GSHIFT] is the number of the thread whose stack contains the
   address, 0 for the rest. 64-bit programs take the stacks from the mmap area (up to 256 GB, the granule is 1 MB). The
   other programs have 4 GB and take them below 4 GB (emu_map_low: the loader allocates them from 0x20000000 to
   0x60000000, shared with the heap: about 900 stacks of 1 MB). */
#ifdef __LP64__
#define GSHIFT 20
#define NOWNER (1 << 18)
#else
#define GSHIFT 16
#define NOWNER 65536
#endif
#define GRAIN (1UL << GSHIFT)
static volatile unsigned short owner[NOWNER];
static volatile int tlock;          /* state, detached, the choice of a free slot; the keys and their destructors */

/* The number of the thread that runs this code (1: the main thread). There is no register that
   holds it: the thread is the one whose stack contains the stack pointer. Anything that is not the stack
   of a thread is the stack of the main thread. */
unsigned long emu_tself(void) {
  unsigned long g = (unsigned long)__builtin_frame_address(0) >> GSHIFT;
  unsigned id = g < NOWNER ? owner[g] : 0;

  return id ? id : 1;
}
#define CUR T[emu_tself()]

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

  emu_lock(&tlock);
  for (i = TLV_KEY + 1; i < MAXKEYS; i++)
    if (!key_used[i]) {
      key_dtor[i] = dtor;

      for (int t = 1; t <= tmax; t++)
        T[t]->keys[i] = NULL;
      __atomic_store_n(&key_used[i], 1, REL);
      emu_unlock(&tlock);
      *key = i;
      return 0;
    }
  emu_unlock(&tlock);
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

/* The struct of a new slot, from chunks of the mmap area (malloc takes locks of its own). Called with tlock held. */
static struct thr* thr_alloc(void) {
  static char* chunk;
  static size_t left;
  struct thr* t;

  if (left < sizeof *t) {
    void* p = mmap(0, 1 << 16, 3, 0x1002, -1, 0);

    if ((long)p == -1 || !p)
      return NULL;
    chunk = p;
    left = 1 << 16;
  }

  t = (struct thr*)chunk;
  chunk += (sizeof *t + 15) & ~(size_t)15;
  left -= (sizeof *t + 15) & ~(size_t)15;
  return t;
}

int pthread_create(unsigned long* t, const void* attr, void* (*fn)(void*), void* arg) {
  const struct attr* a = attr;
  int id, e;
  int detach = a && a->sig == 0x54544152 && a->detach;
  size_t size = a && a->sig == 0x54544152 ? a->stack : DEF_STACK;
  struct thr* th = NULL;

  size = (size + GRAIN - 1) & ~(size_t)(GRAIN - 1);

  /* A free slot: unused, or the thread has ended and nobody will join it. */
  emu_lock(&tlock);
  for (id = 2; id <= MAXT; id++) {
    if (!T[id]) {
      th = thr_alloc();
      if (!th)
        id = MAXT + 1;
      else {
        T[id] = th;
        if (id > tmax)
          tmax = id;
      }
      break;
    }

    if (!T[id]->state || (T[id]->detached && !T[id]->tid)) {
      th = T[id];
      break;
    }
  }

  if (id > MAXT) {
    emu_unlock(&tlock);
    return EAGAIN;
  }

  th->state = 1;
  th->detached = detach;
  th->tid = id;
  emu_unlock(&tlock);

  if (!th->stack || th->stack_size != size) {
#ifdef __LP64__
    void* p = mmap(0, size + GRAIN, 3, 0x1002, -1, 0);
#else
    void* p = emu_map_low(0, size + GRAIN, 3, 0x1002, -1, 0);
#endif
    unsigned long base;

    if ((long)p == -1 || !p) {
      th->state = 0;
      th->tid = 0;
      return EAGAIN;
    }

    base = ((unsigned long)p + GRAIN - 1) & ~(GRAIN - 1);
    if ((base + size) >> GSHIFT > NOWNER) { /* beyond the table: give it back */
      munmap(p, size + GRAIN);
      th->state = 0;
      th->tid = 0;
      return EAGAIN;
    }

    /* The stack of another size stays mapped: the thread that ended may still run on it (the slot is free as soon as
       tid is 0), so it cannot be unmapped here. */
    for (unsigned long g = (unsigned long)th->stack >> GSHIFT, e = g + (th->stack_size >> GSHIFT); g < e; g++)
      owner[g] = 0;
    th->stack = (void*)base;
    th->stack_size = size;
    for (unsigned long g = base >> GSHIFT, e = g + (size >> GSHIFT); g < e; g++)
      owner[g] = (unsigned short)id;
  }

  unsigned long block[6] = {(unsigned long)thread_main, (unsigned long)fn, (unsigned long)arg,
                            (unsigned long)th->stack, size, id};
  th->result = NULL;
  th->err = 0;
  memset(th->keys, 0, sizeof th->keys);
  th->sjlj = NULL;
  __atomic_add_fetch(&emu_threads, 1, SEQ);
  e = emu_tnew(block);

  if (e) {
    __atomic_sub_fetch(&emu_threads, 1, SEQ);
    th->state = 0;
    th->tid = 0;
    return e;
  }
  *t = id;
  return 0;
}

void pthread_exit(void* r) {
  int id = emu_tself();

  /* Destructors of the keys: up to 4 rounds, as PTHREAD_DESTRUCTOR_ITERATIONS is 4 on Darwin.
     As in Apple's libpthread (_pthread_tsd_cleanup_key), the value of every key is set to NULL
     before its destructor runs, also for a key without a destructor. */
  for (int round = 0; round < 4; round++) {
    int again = 0;

    for (int i = 0; i < MAXKEYS; i++)
      if (key_used[i] && T[id]->keys[i]) {
        void* v = T[id]->keys[i];
        T[id]->keys[i] = NULL;
        if (key_dtor[i]) {
          key_dtor[i](v);
          again = 1;
        }
      }
    if (!again)
      break;
  }

  emu_tls_free();
  if (id != 1)
    __atomic_sub_fetch(&emu_threads, 1, SEQ);
  T[id]->result = r;
  emu_texit(&T[id]->tid);
}

int pthread_join(unsigned long t, void** r) {
  if (t < 1 || t > MAXT || !T[t] || !T[t]->state)
    return ESRCH;
  if (t == emu_tself())
    return EDEADLK;
  if (T[t]->detached)
    return EINVAL;

  int tid;

  while ((tid = __atomic_load_n(&T[t]->tid, ACQ)))
    emu_fwait(&T[t]->tid, tid, NOTIMEOUT);

  emu_lock(&tlock);
  if (T[t]->state != 1 || T[t]->detached) { /* another thread has joined or detached it */
    emu_unlock(&tlock);
    return ESRCH;
  }

  if (r)
    *r = T[t]->result;
  T[t]->state = 0;
  emu_unlock(&tlock);
  return 0;
}

int pthread_detach(unsigned long t) {
  int e = 0;

  if (t < 1 || t > MAXT || !T[t] || !T[t]->state)
    return ESRCH;
  emu_lock(&tlock);
  if (T[t]->state != 1)
    e = ESRCH;
  else if (T[t]->detached)
    e = EINVAL;
  else if (!T[t]->tid)
    T[t]->state = 0; /* it has ended */
  else
    T[t]->detached = 1;
  emu_unlock(&tlock);
  return e;
}

void* pthread_self(void) {
  return (void*)emu_tself();
}

int pthread_equal(unsigned long a, unsigned long b) {
  return a == b;
}

int pthread_main_np(void) {
  return emu_tself() == 1;
}

int pthread_threadid_np(unsigned long t, uint64_t* id) {
  *id = t ? t : emu_tself();
  return 0;
}

int sched_yield(void) {
  emu_tyield();
  return 0;
}

/* --- time --- */
extern int gettimeofday(struct timeval*, void*);

extern int emu_clock_ns(int id, uint64_t* ns);
extern unsigned long emu_wait_us(uint64_t ns);

/* Microseconds from now to an absolute time of a timespec of CLOCK_REALTIME. With --fixed-clock the clocks stand
   still: gettimeofday starts at 0, clock_gettime (arm64, x86_64) at a large value, and the deadline says which one it
   came from. With green threads waits run on a virtual clock in the loader, so a long wait costs nothing when no
   thread can run. */
static unsigned long rel_us(const struct timespec* ts) {
  long long abs = (long long)ts->tv_sec * 1000000 + ts->tv_nsec / 1000, now;
  uint64_t ns;

  if (emu_clock_ns(0, &ns) == 0) {
    uint64_t deadline;

    if (ts->tv_sec < 0)
      return 0;
    if ((unsigned long long)ts->tv_sec > 100000000000ULL)
      return NOTIMEOUT;
    deadline = (uint64_t)ts->tv_sec * 1000000000u + (uint64_t)ts->tv_nsec;
    return deadline > ns ? emu_wait_us(deadline - ns) : 0;
  }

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
  volatile int word = 0; /* nobody wakes it: the wait ends with the timeout */
  unsigned long u = us > 0x7ffffff0UL ? 0x7ffffff0UL : (unsigned long)us;
  emu_fwait(&word, 0, u);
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
  volatile int lock; /* the futex word: 0 free, 1 locked, 2 locked with waiters */
  int owner, count, type;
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
  p->lock = p->owner = p->count = 0;
  p->type = attr ? ((const struct mattr*)attr)->type : 0;
  return 0;
}

int pthread_mutex_destroy(void* m) {
  ((struct mtx*)m)->sig = 0;
  return 0;
}

/* A static initializer of the error checking or recursive kind turns into the type on first use. The other
   words are 0 in the initializer, so two threads that do this at the same time write the same values. */
static struct mtx* mprep(void* m) {
  struct mtx* p = m;
  long sig = p->sig;

  if (sig == SIG_ERRORCHECK || sig == SIG_RECURSIVE) {
    p->type = sig == SIG_RECURSIVE ? 2 : 1;
    p->sig = SIG_MUTEX;
  }

  return p;
}

int pthread_mutex_trylock(void* m) {
  struct mtx* p = mprep(m);
  int me = emu_tself(), c = 0;

  if (p->type && p->owner == me && p->type == 2) {
    p->count++;
    return 0;
  }

  if (!__atomic_compare_exchange_n(&p->lock, &c, 1, 0, ACQ, __ATOMIC_RELAXED))
    return EBUSY;
  p->owner = me;
  p->count = 1;
  return 0;
}

int pthread_mutex_lock(void* m) {
  struct mtx* p = mprep(m);
  int me = emu_tself();

  if (p->type && p->owner == me) {
    if (p->type == 2) {
      p->count++;
      return 0;
    }

    return EDEADLK;
  }

  emu_lock(&p->lock); /* a self-deadlock of a normal mutex ends in the deadlock report of the loader (green threads) */
  p->owner = me;
  p->count = 1;
  return 0;
}

int pthread_mutex_unlock(void* m) {
  struct mtx* p = mprep(m);

  if (p->type && p->owner != (int)emu_tself())
    return EPERM;
  if (!p->owner)
    return p->type ? EPERM : 0;
  if (--p->count > 0)
    return 0;
  p->owner = 0;
  emu_unlock(&p->lock);
  return 0;
}

/* --- condition variables --- */
/* The word after the signature counts the signals. A waiter reads it before it releases the mutex and sleeps
   while it is unchanged, so a signal between the release and the sleep is not lost. */
struct cnd {
  long sig;
  volatile int seq;
};

int pthread_cond_init(void* c, const void* a) {
  (void)a;
  ((struct cnd*)c)->sig = 0x3CB0B1BB;
  ((struct cnd*)c)->seq = 0;
  return 0;
}

int pthread_cond_destroy(void* c) {
  (void)c;
  return 0;
}

int pthread_cond_signal(void* c) {
  struct cnd* p = c;
  __atomic_add_fetch(&p->seq, 1, SEQ);
  emu_fwake(&p->seq, 1);
  return 0;
}

int pthread_cond_broadcast(void* c) {
  struct cnd* p = c;
  __atomic_add_fetch(&p->seq, 1, SEQ);
  emu_fwake(&p->seq, -1);
  return 0;
}

static int cond_wait(void* c, void* m, unsigned long us) {
  struct cnd* cv = c;
  struct mtx* p = mprep(m);
  int count = p->count, r, me = emu_tself();

  if (p->owner != me)
    return EPERM;
  int seq = __atomic_load_n(&cv->seq, SEQ);

  p->owner = 0;
  emu_unlock(&p->lock);
  r = emu_fwait(&cv->seq, seq, us);
  emu_lock(&p->lock);
  p->owner = me;
  p->count = count;
  return r == 1 ? ETIMEDOUT : 0;
}

int pthread_cond_wait(void* c, void* m) {
  return cond_wait(c, m, NOTIMEOUT);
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
  volatile int state;
}; /* 0 new, 1 running, 2 done */

int pthread_once(void* o, void (*fn)(void)) {
  struct once* p = o;
  int s = 0;

  if (__atomic_load_n(&p->state, ACQ) == 2)
    return 0;
  if (__atomic_compare_exchange_n(&p->state, &s, 1, 0, ACQ, __ATOMIC_RELAXED)) {
    fn();
    __atomic_store_n(&p->state, 2, REL);
    emu_fwake(&p->state, -1);
    return 0;
  }

  while (__atomic_load_n(&p->state, ACQ) == 1)
    emu_fwait(&p->state, 1, NOTIMEOUT);
  return 0;
}

/* --- read-write locks --- */
/* state: -1 held by a writer, otherwise the number of readers. Every change wakes the waiters, which look again. */
struct rw {
  long sig;
  volatile int state;
  int writer;
};

int pthread_rwlock_init(void* l, const void* a) {
  struct rw* p = l;
  (void)a;
  p->sig = 0x2DA8B3B4;
  p->state = p->writer = 0;
  return 0;
}

int pthread_rwlock_destroy(void* l) {
  (void)l;
  return 0;
}

int pthread_rwlock_tryrdlock(void* l) {
  struct rw* p = l;
  int s = __atomic_load_n(&p->state, ACQ);

  while (s >= 0)
    if (__atomic_compare_exchange_n(&p->state, &s, s + 1, 0, ACQ, __ATOMIC_RELAXED))
      return 0;
  return EBUSY;
}

int pthread_rwlock_trywrlock(void* l) {
  struct rw* p = l;
  int s = 0;

  if (!__atomic_compare_exchange_n(&p->state, &s, -1, 0, ACQ, __ATOMIC_RELAXED))
    return EBUSY;
  p->writer = emu_tself();
  return 0;
}

int pthread_rwlock_rdlock(void* l) {
  struct rw* p = l;

  for (;;) {
    int s = __atomic_load_n(&p->state, ACQ);

    if (s < 0)
      emu_fwait(&p->state, s, NOTIMEOUT);
    else if (__atomic_compare_exchange_n(&p->state, &s, s + 1, 0, ACQ, __ATOMIC_RELAXED))
      return 0;
  }
}

int pthread_rwlock_wrlock(void* l) {
  struct rw* p = l;

  for (;;) {
    int s = __atomic_load_n(&p->state, ACQ);

    if (s) {
      emu_fwait(&p->state, s, NOTIMEOUT);
      continue;
    }

    if (__atomic_compare_exchange_n(&p->state, &s, -1, 0, ACQ, __ATOMIC_RELAXED))
      break;
  }

  p->writer = emu_tself();
  return 0;
}

int pthread_rwlock_unlock(void* l) {
  struct rw* p = l;
  int s = __atomic_load_n(&p->state, ACQ);

  if (s < 0) {
    p->writer = 0;
    __atomic_store_n(&p->state, 0, REL);
  } else if (s > 0) {
    while (!__atomic_compare_exchange_n(&p->state, &s, s - 1, 0, REL, __ATOMIC_RELAXED))
      ;
    if (s > 1)
      return 0;
  } else {
    return EPERM;
  }

  emu_fwake(&p->state, -1);
  return 0;
}

/* --- __ulock and os_sync (libc++ waits and wakes with these) --- */
static int differs(const void* a, uint64_t v, size_t size) {
  switch (size) {
    case 8:
      return *(const volatile uint64_t*)a != v;
    case 2:
      return *(const volatile uint16_t*)a != (uint16_t)v;
    case 1:
      return *(const volatile uint8_t*)a != (uint8_t)v;
    default:
      return *(const volatile uint32_t*)a != (uint32_t)v;
  }
}

/* Wait while the SIZE bytes at ADDR equal V: 0 woken or changed, 1 timeout (US = -1: none). The loader waits
   on words of 4 bytes. A wait on another size waits on the first 4 bytes and looks again every 10 ms, because
   a change of the other bytes alone does not end the wait of the futex. */
static int wait_addr(void* addr, uint64_t v, size_t size, unsigned long us) {
  if (differs(addr, v, size))
    return 0;
  if (size == 4)
    return emu_fwait(addr, (unsigned)v, us) == 1;

  for (;;) {
    unsigned long slice = us != NOTIMEOUT && us < 10000 ? us : 10000;
    int r = emu_fwait(addr, *(volatile unsigned*)addr, slice);

    if (r != 1 || differs(addr, v, size))
      return 0;
    if (us != NOTIMEOUT) {
      us -= slice;
      if (!us)
        return 1;
    }
  }
}

int __ulock_wait(unsigned op, void* addr, unsigned long long v, unsigned t) {
  return wait_addr(addr, v, (op & 0xff) == 5 ? 8 : 4, t ? t : NOTIMEOUT) ? -ETIMEDOUT : 0;
}

int __ulock_wake(unsigned op, void* addr, unsigned long long v) {
  (void)v;
  return emu_fwake(addr, op & 0x100 ? -1 : 1) ? 0 : -ENOENT;
}

int os_sync_wait_on_address(void* a, unsigned long long v, size_t s, unsigned long f) {
  (void)f;
  wait_addr(a, v, s, NOTIMEOUT);
  return 0;
}

int os_sync_wait_on_address_with_timeout(void* a, unsigned long long v, size_t s, unsigned long f,
                                         unsigned c, unsigned long long ns) {
  (void)f;
  (void)c;

  if (wait_addr(a, v, s, ns / 1000 > 0x7ffffff0ULL ? 0x7ffffff0UL : (unsigned long)(ns / 1000))) {
    errno = ETIMEDOUT;
    return -1;
  }

  return 0;
}

int os_sync_wake_by_address_any(void* a, size_t s, unsigned long f) {
  (void)s;
  (void)f;

  if (emu_fwake(a, 1))
    return 0;
  errno = ENOENT;
  return -1;
}

int os_sync_wake_by_address_all(void* a, size_t s, unsigned long f) {
  (void)s;
  (void)f;

  if (emu_fwake(a, -1))
    return 0;
  errno = ENOENT;
  return -1;
}
