/* Threads and the pthread functions of the C library.

   A guest thread is a green thread (the loader switches between them on one CPU, see src/loader/core/scheduler.h)
   or, with --native, a thread of the host. Both run this code, so it uses atomic operations, and the loader
   offers the same two calls for waiting: emu_fwait(address, value, microseconds) sleeps while the word at
   address still has the value (a futex), emu_fwake(address, n) wakes waiters of an address. Nothing here
   assumes that no other thread runs between two instructions.

   The types are those of Darwin: a mutex, condition, once control and rwlock start with a word with a signature,
   the rest is ours. pthread_t is a pointer to the struct thr of the thread, as in Darwin, where the first two words
   of the thread (the signature and the list of cleanup handlers) are what pthread_cleanup_push and pop use. The
   thread number (1 is the main thread) is thr.id. */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#define MAXT 4096 /* threads at a time, the main thread included */
#define MAXKEYS 512 /* PTHREAD_KEYS_MAX of Darwin */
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

#define SIG_THREAD 0x54485244
struct cleanup {
  void (*routine)(void*);
  void* arg;
  struct cleanup* next;
};

struct thr {
  long sig;            /* the first two members are the layout that pthread_cleanup_push expects */
  struct cleanup* cleanup;
  int id;
  volatile int cancel_pending;
  int cancel_off;       /* pthread_setcancelstate: PTHREAD_CANCEL_DISABLE */
  int cancel_async;     /* pthread_setcanceltype: stored, a cancel takes place at a cancellation point anyway */
  volatile unsigned long cwait; /* the word of the wait that pthread_cancel wakes, 0 when not in such a wait */
  char name[64];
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
static struct thr main_thr = {.sig = SIG_THREAD, .id = 1, .state = 1, .tid = 1};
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
  if (key >= MAXKEYS || !key_used[key])
    return EINVAL;
  CUR->keys[key] = (void*)v;
  return 0;
}

void* pthread_getspecific(key_t_ key) {
  return key < MAXKEYS ? CUR->keys[key] : NULL;
}

/* --- threads --- */
/* pthread_attr_t is the signature and 36 (32-bit) or 56 bytes. */
struct attr {
  long sig;
  size_t stack;
  size_t guard;
  int detach;
  int inherit, policy, priority;
};

#define SIG_ATTR 0x54544152

int pthread_attr_init(void* a) {
  struct attr* p = a;
  p->sig = SIG_ATTR;
  p->stack = DEF_STACK;
  p->guard = 4096;
  p->detach = 0;
  p->inherit = 1; /* PTHREAD_INHERIT_SCHED */
  p->policy = 1;  /* SCHED_OTHER */
  p->priority = 31;
  return 0;
}

#define ATTR(a) ((struct attr*)(a))
#define CATTR(a) ((const struct attr*)(a))
#define ATTR_OK(a) ((a) && ATTR(a)->sig == SIG_ATTR)

int pthread_attr_destroy(void* a) {
  if (!ATTR_OK(a))
    return EINVAL;
  ATTR(a)->sig = 0;
  return 0;
}

int pthread_attr_getstacksize(const void* a, size_t* s) {
  if (!ATTR_OK(a))
    return EINVAL;
  *s = CATTR(a)->stack;
  return 0;
}

int pthread_attr_setstacksize(void* a, size_t s) {
  if (!ATTR_OK(a) || s < 16384 || (s & 4095))
    return EINVAL;
  ATTR(a)->stack = s;
  return 0;
}

/* The runtime allocates the stack of a thread itself (emu_tself finds the thread by it), so only the size of a stack
   that the program passes is used. */
int pthread_attr_setstack(void* a, void* addr, size_t s) {
  (void)addr;
  return pthread_attr_setstacksize(a, s);
}

int pthread_attr_getstack(const void* a, void** addr, size_t* s) {
  if (!ATTR_OK(a))
    return EINVAL;
  *addr = NULL;
  *s = CATTR(a)->stack;
  return 0;
}

int pthread_attr_getdetachstate(const void* a, int* d) {
  if (!ATTR_OK(a))
    return EINVAL;
  *d = CATTR(a)->detach ? 2 : 1;
  return 0;
}

int pthread_attr_setdetachstate(void* a, int d) {
  if (!ATTR_OK(a) || (d != 1 && d != 2))
    return EINVAL;
  ATTR(a)->detach = d == 2;
  return 0;
}

int pthread_attr_getguardsize(const void* a, size_t* s) {
  if (!ATTR_OK(a))
    return EINVAL;
  *s = CATTR(a)->guard;
  return 0;
}

int pthread_attr_setguardsize(void* a, size_t s) {
  if (!ATTR_OK(a))
    return EINVAL;
  ATTR(a)->guard = s;
  return 0;
}

int pthread_attr_getinheritsched(const void* a, int* v) {
  if (!ATTR_OK(a))
    return EINVAL;
  *v = CATTR(a)->inherit;
  return 0;
}

int pthread_attr_setinheritsched(void* a, int v) {
  if (!ATTR_OK(a) || (v != 1 && v != 2))
    return EINVAL;
  ATTR(a)->inherit = v;
  return 0;
}

int pthread_attr_getschedpolicy(const void* a, int* v) {
  if (!ATTR_OK(a))
    return EINVAL;
  *v = CATTR(a)->policy;
  return 0;
}

int pthread_attr_setschedpolicy(void* a, int v) {
  if (!ATTR_OK(a) || v < 1 || v > 4) /* SCHED_OTHER, SCHED_FIFO, SCHED_RR */
    return EINVAL;
  ATTR(a)->policy = v;
  return 0;
}

int pthread_attr_getschedparam(const void* a, int* param) {
  if (!ATTR_OK(a))
    return EINVAL;
  *param = CATTR(a)->priority;
  return 0;
}

int pthread_attr_setschedparam(void* a, const int* param) {
  if (!ATTR_OK(a))
    return EINVAL;
  ATTR(a)->priority = *param;
  return 0;
}

int pthread_attr_getscope(const void* a, int* v) {
  if (!ATTR_OK(a))
    return EINVAL;
  *v = 1; /* PTHREAD_SCOPE_SYSTEM */
  return 0;
}

int pthread_attr_setscope(void* a, int s) {
  if (!ATTR_OK(a) || s != 1)
    return s == 2 ? ENOTSUP : EINVAL; /* PTHREAD_SCOPE_PROCESS */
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
  int detach = a && a->sig == SIG_ATTR && a->detach;
  size_t size = a && a->sig == SIG_ATTR ? a->stack : DEF_STACK;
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

  th->sig = SIG_THREAD;
  th->id = id;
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
  th->cleanup = NULL;
  th->cancel_pending = th->cancel_off = th->cancel_async = 0;
  th->cwait = 0;
  th->name[0] = 0;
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
  *t = (unsigned long)th;
  return 0;
}

/* The thread of a pthread_t, NULL if there is none (never started, or joined). */
static struct thr* tptr(unsigned long t) {
  struct thr* th = (struct thr*)t;

  if (!th || (t & (sizeof(long) - 1)) || th->sig != SIG_THREAD)
    return NULL;
  if (th->id < 1 || th->id > MAXT || T[th->id] != th || !th->state)
    return NULL;
  return th;
}

#define PTHREAD_CANCELED ((void*)1)

void pthread_exit(void* r) {
  int id = emu_tself();
  struct thr* th = T[id];

  /* The cleanup handlers run first, then the destructors of the keys. */
  while (th->cleanup) {
    struct cleanup* c = th->cleanup;

    th->cleanup = c->next;
    c->routine(c->arg);
  }

  /* Destructors of the keys: up to 4 rounds, as PTHREAD_DESTRUCTOR_ITERATIONS is 4 on Darwin.
     As in Apple's libpthread (_pthread_tsd_cleanup_key), the value of every key is set to NULL
     before its destructor runs, also for a key without a destructor. */
  for (int round = 0; round < 4; round++) {
    int again = 0;

    for (int i = 0; i < MAXKEYS; i++)
      if (key_used[i] && th->keys[i]) {
        void* v = th->keys[i];
        th->keys[i] = NULL;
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
  th->result = r;
  emu_texit(&th->tid);
}

/* --- cancellation --- */
/* Deferred only: a pending cancel takes effect at a cancellation point (pthread_testcancel, a wait of a condition
   variable, pthread_join, sleep, usleep, nanosleep), also when the thread is blocked in one. PTHREAD_CANCEL_ASYNCHRONOUS
   is accepted, but a thread that never reaches a cancellation point is not canceled. Blocking system calls such as
   read are no cancellation points. */
static void cancel_point(void) {
  struct thr* th = CUR;

  if (__atomic_load_n(&th->cancel_pending, SEQ) && !th->cancel_off) {
    th->cancel_pending = 0;
    pthread_exit(PTHREAD_CANCELED);
  }
}

/* emu_fwait for a cancellation point. A pending cancel ends the wait at once (returns 0: woken). */
static int cwait(volatile void* addr, unsigned val, unsigned long us) {
  struct thr* th = CUR;
  int r;

  __atomic_store_n(&th->cwait, (unsigned long)addr, SEQ);
  if (__atomic_load_n(&th->cancel_pending, SEQ) && !th->cancel_off)
    r = 0;
  else
    r = emu_fwait(addr, val, us);
  __atomic_store_n(&th->cwait, 0, SEQ);
  return r;
}

void pthread_testcancel(void) {
  cancel_point();
}

int pthread_setcancelstate(int state, int* old) {
  struct thr* th = CUR;

  if (state != 0 && state != 1)
    return EINVAL;
  if (old)
    *old = th->cancel_off ? 0 : 1;
  th->cancel_off = !state;
  return 0;
}

int pthread_setcanceltype(int type, int* old) {
  struct thr* th = CUR;

  if (type != 0 && type != 2)
    return EINVAL;
  if (old)
    *old = th->cancel_async ? 0 : 2;
  th->cancel_async = !type;
  return 0;
}

int pthread_cancel(unsigned long t) {
  struct thr* th = tptr(t);

  if (!th || !th->tid)
    return ESRCH;
  __atomic_store_n(&th->cancel_pending, 1, SEQ);

  /* The target may be in a wait that it entered after it looked at the flag: wake it again until it has left the wait.
     A thread that has disabled cancellation goes back to waiting, so stop for it. */
  for (int i = 0; i < 1000000 && th->tid && !th->cancel_off; i++) {
    unsigned long a = __atomic_load_n(&th->cwait, SEQ);

    if (!a)
      break;
    emu_fwake((volatile void*)a, -1);
    emu_tyield();
  }
  return 0;
}

int pthread_join(unsigned long t, void** r) {
  struct thr* th = tptr(t);
  int tid;

  if (!th)
    return ESRCH;
  if (th == CUR)
    return EDEADLK;
  if (th->detached)
    return EINVAL;

  cancel_point();
  while ((tid = __atomic_load_n(&th->tid, ACQ))) {
    cwait(&th->tid, tid, NOTIMEOUT);
    cancel_point();
  }

  emu_lock(&tlock);
  if (th->state != 1 || th->detached) { /* another thread has joined or detached it */
    emu_unlock(&tlock);
    return ESRCH;
  }

  if (r)
    *r = th->result;
  th->state = 0;
  emu_unlock(&tlock);
  return 0;
}

int pthread_detach(unsigned long t) {
  struct thr* th = tptr(t);
  int e = 0;

  if (!th)
    return ESRCH;
  emu_lock(&tlock);
  if (th->state != 1)
    e = ESRCH;
  else if (th->detached)
    e = EINVAL;
  else if (!th->tid)
    th->state = 0; /* it has ended */
  else
    th->detached = 1;
  emu_unlock(&tlock);
  return e;
}

void* pthread_self(void) {
  return CUR;
}

int pthread_equal(unsigned long a, unsigned long b) {
  return a == b;
}

int pthread_main_np(void) {
  return emu_tself() == 1;
}

int pthread_threadid_np(unsigned long t, uint64_t* id) {
  struct thr* th = t ? tptr(t) : CUR;

  if (!th)
    return ESRCH;
  *id = th->id;
  return 0;
}

int pthread_setname_np(const char* name) {
  strncpy(CUR->name, name, sizeof CUR->name - 1);
  CUR->name[sizeof CUR->name - 1] = 0;
  return 0;
}

int pthread_getname_np(unsigned long t, char* name, size_t len) {
  struct thr* th = tptr(t);

  if (!th)
    return ESRCH;
  if (len) { /* a name that does not fit is cut off */
    strncpy(name, th->name, len - 1);
    name[len - 1] = 0;
  }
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
  volatile int word = 0; /* nobody wakes it but pthread_cancel: the wait ends with the timeout */
  unsigned long u = us > 0x7ffffff0UL ? 0x7ffffff0UL : (unsigned long)us;

  cancel_point();
  cwait(&word, 0, u);
  cancel_point();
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

/* pthread_mutexattr_t is the signature and 8 bytes (32-bit) or 8 + 8 bytes. */
struct mattr {
  long sig;
  unsigned char type, pshared, protocol, policy;
  short prioceiling;
};

#define SIG_MUTEX 0x32AAABA7
#define SIG_ERRORCHECK 0x32AAABA1
#define SIG_RECURSIVE 0x32AAABA2

int pthread_mutexattr_init(void* a) {
  struct mattr* p = a;

  p->sig = 0x4D555458;
  p->type = 0;
  p->pshared = 2; /* PTHREAD_PROCESS_PRIVATE */
  p->protocol = 0; /* PTHREAD_PRIO_NONE */
  p->policy = 1;  /* _PTHREAD_MUTEX_POLICY_FAIRSHARE */
  p->prioceiling = 0;
  return 0;
}

int pthread_mutexattr_destroy(void* a) {
  ((struct mattr*)a)->sig = 0;
  return 0;
}

int pthread_mutexattr_settype(void* a, int t) {
  /* Darwin: PTHREAD_MUTEX_NORMAL 0, ERRORCHECK 1, RECURSIVE 2. */
  if (t < 0 || t > 2)
    return EINVAL;
  ((struct mattr*)a)->type = (unsigned char)t;
  return 0;
}

int pthread_mutexattr_gettype(const void* a, int* t) {
  *t = ((const struct mattr*)a)->type;
  return 0;
}

int pthread_mutexattr_getpshared(const void* a, int* v) {
  *v = ((const struct mattr*)a)->pshared;
  return 0;
}

int pthread_mutexattr_setpshared(void* a, int v) {
  if (v != 1 && v != 2)
    return EINVAL;
  ((struct mattr*)a)->pshared = (unsigned char)v;
  return 0;
}

int pthread_mutexattr_getprotocol(const void* a, int* v) {
  *v = ((const struct mattr*)a)->protocol;
  return 0;
}

int pthread_mutexattr_setprotocol(void* a, int v) {
  if (v < 0 || v > 2) /* PTHREAD_PRIO_NONE, INHERIT, PROTECT */
    return EINVAL;
  ((struct mattr*)a)->protocol = (unsigned char)v;
  return 0;
}

int pthread_mutexattr_getprioceiling(const void* a, int* v) {
  *v = ((const struct mattr*)a)->prioceiling;
  return 0;
}

int pthread_mutexattr_setprioceiling(void* a, int v) {
  if (v < -32768 || v > 32767)
    return EINVAL;
  ((struct mattr*)a)->prioceiling = (short)v;
  return 0;
}

int pthread_mutexattr_getpolicy_np(const void* a, int* v) {
  *v = ((const struct mattr*)a)->policy;
  return 0;
}

int pthread_mutexattr_setpolicy_np(void* a, int v) {
  if (v != 1 && v != 3) /* FAIRSHARE_NP, FIRSTFIT_NP */
    return EINVAL;
  ((struct mattr*)a)->policy = (unsigned char)v;
  return 0;
}

int pthread_mutex_getprioceiling(const void* m, int* v) {
  (void)m;
  *v = 0;
  return 0;
}

int pthread_mutex_setprioceiling(void* m, int v, int* old) {
  (void)m;
  (void)v;
  *old = 0;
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
  struct mtx* p = m;

  if (p->sig != SIG_MUTEX && p->sig != SIG_ERRORCHECK && p->sig != SIG_RECURSIVE)
    return EINVAL;
  if (__atomic_load_n(&p->lock, ACQ))
    return EBUSY;
  p->sig = 0;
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
  cancel_point(); /* with the mutex held, as a cleanup handler expects it */
  int seq = __atomic_load_n(&cv->seq, SEQ);

  p->owner = 0;
  emu_unlock(&p->lock);
  r = cwait(&cv->seq, seq, us);
  emu_lock(&p->lock);
  p->owner = me;
  p->count = count;
  cancel_point();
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

/* --- attributes of condition variables and rwlocks, and the rest of the thread interface --- */
/* Both attribute types are the signature and a word for the sharing; 0 stands for PTHREAD_PROCESS_PRIVATE (2). */
struct pattr {
  long sig;
  int pshared;
};

int pthread_condattr_getpshared(const void* a, int* v) {
  int p = ((const struct pattr*)a)->pshared;

  *v = p ? p : 2;
  return 0;
}

int pthread_condattr_setpshared(void* a, int v) {
  if (v != 1 && v != 2)
    return EINVAL;
  ((struct pattr*)a)->pshared = v;
  return 0;
}

int pthread_rwlockattr_init(void* a) {
  ((struct pattr*)a)->sig = 0x2DA8B3B0;
  ((struct pattr*)a)->pshared = 2;
  return 0;
}

int pthread_rwlockattr_destroy(void* a) {
  ((struct pattr*)a)->sig = 0;
  return 0;
}

int pthread_rwlockattr_getpshared(const void* a, int* v) {
  *v = ((const struct pattr*)a)->pshared;
  return 0;
}

int pthread_rwlockattr_setpshared(void* a, int v) {
  return pthread_condattr_setpshared(a, v);
}

/* There is no signal delivery to another thread. Signal 0 only tests that the thread exists; a signal to the calling
   thread is raise. */
int pthread_kill(unsigned long t, int sig) {
  extern int raise(int);
  struct thr* th = tptr(t);

  if (!th || !th->tid)
    return ESRCH;
  if (sig < 0 || sig >= 32)
    return EINVAL;
  if (!sig)
    return 0;
  if (th != CUR)
    return ENOSYS;
  raise(sig);
  return 0;
}

/* Wakes every waiter: a waiter of Darwin's condition variables wakes up for the signal of another thread too, as POSIX
   allows spurious wakeups. */
int pthread_cond_signal_thread_np(void* c, unsigned long t) {
  (void)t;
  return pthread_cond_broadcast(c);
}

int pthread_yield_np(void) {
  emu_tyield();
  return 0;
}

int pthread_is_threaded_np(void) {
  return emu_threads != 0;
}

int pthread_cpu_number_np(unsigned long* n) {
  *n = 0;
  return 0;
}

int pthread_getconcurrency(void) {
  return 0;
}

int pthread_setconcurrency(int n) {
  return n < 0 ? EINVAL : 0;
}

int pthread_setschedparam(unsigned long t, int policy, const int* param) {
  (void)policy;
  (void)param;
  return tptr(t) ? 0 : ESRCH;
}

/* The stack of a thread, the high address and the size. The main thread has the stack of the loader: its size is the
   8 MB that Darwin gives it, and the address is the top of the page that holds the stack pointer. */
size_t pthread_get_stacksize_np(unsigned long t) {
  struct thr* th = tptr(t);

  return !th ? 0 : th->stack ? th->stack_size : (size_t)8 << 20;
}

void* pthread_get_stackaddr_np(unsigned long t) {
  struct thr* th = tptr(t);

  if (!th)
    return NULL;
  return th->stack ? (char*)th->stack + th->stack_size : (void*)(((unsigned long)__builtin_frame_address(0) | 4095) + 1);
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
