/* A subset of libdispatch (libSystem) on the threads of this C library: queues (serial, concurrent and the global
   ones), groups, semaphores, dispatch_once and dispatch_apply. Xcode's ld uses it to link in parallel and to
   hash in parallel; libcodedirectory uses it for the hashes of a code signature.

   Work goes into one list that a pool of threads takes from. The pool starts a thread when more items wait than
   threads are idle, up to the number of CPUs (16 where there is only one), plus the workers that wait in a call
   of this file (a semaphore, a group, dispatch_sync, dispatch_apply), up to MAXW. A serial queue keeps its own list; one pool thread at a time runs it, in order. The
   thread that calls dispatch_apply or dispatch_group_wait takes part in the work or sleeps; a dispatch_sync on an
   idle queue runs on the calling thread, as libdispatch does. Missing on purpose: the main queue (nothing runs it),
   barriers, timers (dispatch_after), sources, QoS and suspension.

   The waits use the futex calls of the loader (pthread-stubs.c), so they work with green threads and with real ones.
   A block is called through its invoke function (the blocks ABI), so the file needs no -fblocks. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#define MAXW 255 /* workers at a time, with those that wait: the limit of libdispatch for overcommit */
#define MAXT 4096 /* threads of pthread-stubs.c */
#define NOTIMEOUT ((unsigned long)-1)
#define ACQ __ATOMIC_ACQUIRE
#define REL __ATOMIC_RELEASE
#define SEQ __ATOMIC_SEQ_CST
#define FOREVER (~0ULL)
#define ONCE_DONE (~(intptr_t)0)

extern void emu_lock(volatile int* lock);
extern void emu_unlock(volatile int* lock);
extern int emu_fwait(volatile void* addr, unsigned val, unsigned long us); /* 0 woken, 1 timeout, 2 the word differs */
extern int emu_fwake(volatile void* addr, long n);
extern int emu_cpu_count(void);
extern unsigned long emu_tself(void);
extern int pthread_create(unsigned long* t, const void* attr, void* (*fn)(void*), void* arg);
extern int pthread_detach(unsigned long t);
extern int pthread_attr_init(void* a);
extern int pthread_attr_setstacksize(void* a, size_t s);
extern void* _Block_copy(const void*);
extern void _Block_release(const void*);

/* Every object starts like this. The statics have a reference count that never reaches 0. */
enum { K_SERIAL, K_CONCURRENT, K_GLOBAL, K_GROUP, K_SEMAPHORE };
struct obj {
  long magic;
  volatile int refs;
  int kind;
};
#define MAGIC ((long)0x6469737061746368ULL) /* the low half where long has 32 bits */

struct item {
  struct item* next;
  void (*fn)(void*);
  void* ctx;
  int copied;            /* ctx is a block that this item copied */
  struct group* grp;     /* leave this group when the work is done */
  struct queue* target;  /* a notification that waits for its group: the queue to run it on */
  volatile int* done;    /* set to 1 and wake: the caller of a dispatch_sync waits on it */
};

struct queue {
  struct obj o;
  struct item *head, *tail; /* serial queues: the work that waits */
  int scheduled;            /* a drain of the queue is started or runs (or a dispatch_sync runs on this thread) */
  char* label;
};

struct group {
  struct obj o;
  volatile int count;
  struct item* notify;      /* the blocks of dispatch_group_notify, run when count reaches 0 */
};

struct sema {
  struct obj o;
  volatile int value;
};

static volatile int glock;            /* the lists: the pool, the serial queues, the notify lists of groups */
static struct item *pool_head, *pool_tail;
static int pool_pending, pool_idle, pool_threads, pool_blocked;
static unsigned char is_worker[MAXT + 1]; /* by the number of the thread */
static volatile int pool_seq;         /* changes when work arrives: an idle thread sleeps while it is unchanged */

#define STATIC_QUEUE(k) {{MAGIC, 1 << 30, k}, 0, 0, 0, 0}
static struct queue global_queues[4] = {STATIC_QUEUE(K_GLOBAL), STATIC_QUEUE(K_GLOBAL), STATIC_QUEUE(K_GLOBAL),
                                        STATIC_QUEUE(K_GLOBAL)};
struct queue dispatch_main_q __asm__("__dispatch_main_q") = STATIC_QUEUE(K_SERIAL);
char dispatch_queue_attr_concurrent __asm__("__dispatch_queue_attr_concurrent");

typedef void (*block_fn0)(void*);
typedef void (*block_fn1)(void*, size_t);

/* The start of a block (the blocks ABI): the first argument of invoke is the block itself. */
struct block {
  void* isa;
  int flags, reserved;
  block_fn0 invoke;
};

static block_fn0 block_invoke0(void* blk) {
  return ((struct block*)blk)->invoke;
}

static void run_block0(void* blk) {
  block_invoke0(blk)(blk);
}

static void group_leave_internal(struct group* g);
static void queue_item(struct queue* q, struct item* it);

static void run_item(struct item* it) {
  it->fn(it->ctx);

  if (it->copied)
    _Block_release(it->ctx);

  if (it->grp)
    group_leave_internal(it->grp);
  volatile int* done = it->done;
  free(it);

  if (done) {
    __atomic_store_n(done, 1, REL);
    emu_fwake(done, -1);
  }
}

/* ---- the pool ---- */
static void* worker(void* arg) {
  (void)arg;
  is_worker[emu_tself()] = 1;

  for (;;) {
    emu_lock(&glock);

    while (!pool_head) {
      int seq = pool_seq;
      pool_idle++;
      emu_unlock(&glock);
      emu_fwait(&pool_seq, seq, NOTIMEOUT);
      emu_lock(&glock);
      pool_idle--;
    }

    struct item* it = pool_head;
    pool_head = it->next;

    if (!pool_head)
      pool_tail = 0;
    pool_pending--;
    emu_unlock(&glock);
    run_item(it);
  }

  return 0;
}

static void start_worker(void) {
  unsigned long t;
  char attr[64] __attribute__((aligned(8)));

  pthread_attr_init(attr);
#ifdef __LP64__
  pthread_attr_setstacksize(attr, 4 << 20);
#else
  pthread_attr_setstacksize(attr, 1 << 20); /* the stacks of 32-bit programs share 1 GB of address space */
#endif

  if (pthread_create(&t, attr, worker, 0) == 0) {
    pthread_detach(t);
    return;
  }

  emu_lock(&glock);
  pool_threads--;
  emu_unlock(&glock);
}

/* The threads that work at a time: the CPUs of a program with real threads, else 16 (the green threads of the loader
   take turns on one CPU, so more of them still help to overlap waits). */
static int pool_limit(void) {
  int n = emu_cpu_count();

  return n > 1 ? n : 16;
}

/* Called with glock held: may another worker start? */
static int pool_room(void) {
  return pool_threads < MAXW && pool_threads - pool_blocked < pool_limit();
}

/* A worker that is about to wait in this file does not count against the limit, and starts a replacement when work
   waits. Returns what blocking_end needs. */
static int blocking_begin(void) {
  unsigned long me = emu_tself();
  int spawn = 0;

  if (me > MAXT || !is_worker[me])
    return 0;
  emu_lock(&glock);
  pool_blocked++;

  if (pool_pending > pool_idle && pool_room()) {
    pool_threads++;
    spawn = 1;
  }

  emu_unlock(&glock);
  if (spawn)
    start_worker();
  return 1;
}

static void blocking_end(int blocked) {
  if (!blocked)
    return;
  emu_lock(&glock);
  pool_blocked--;
  emu_unlock(&glock);
}

static void pool_push(struct item* it) {
  int spawn = 0;

  it->next = 0;
  emu_lock(&glock);

  if (pool_tail)
    pool_tail->next = it;
  else
    pool_head = it;
  pool_tail = it;
  pool_pending++;
  __atomic_add_fetch(&pool_seq, 1, SEQ);

  if (pool_pending > pool_idle && pool_room()) {
    pool_threads++;
    spawn = 1;
  }

  emu_unlock(&glock);
  emu_fwake(&pool_seq, 1);

  if (spawn)
    start_worker();
}

/* ---- queues ---- */
static void drain(void* qp) {
  struct queue* q = qp;

  for (;;) {
    emu_lock(&glock);
    struct item* it = q->head;

    if (!it) {
      q->scheduled = 0;
      emu_unlock(&glock);
      return;
    }

    q->head = it->next;

    if (!q->head)
      q->tail = 0;
    emu_unlock(&glock);
    run_item(it);
  }
}

static struct item* new_item(void (*fn)(void*), void* ctx) {
  struct item* it = calloc(1, sizeof *it);

  it->fn = fn;
  it->ctx = ctx;
  return it;
}

static void queue_item(struct queue* q, struct item* it) {
  if (q->o.kind != K_SERIAL) {
    pool_push(it);
    return;
  }

  int start = 0;

  it->next = 0;
  emu_lock(&glock);

  if (q->tail)
    q->tail->next = it;
  else
    q->head = it;
  q->tail = it;

  if (!q->scheduled)
    start = q->scheduled = 1;
  emu_unlock(&glock);

  if (start)
    pool_push(new_item(drain, q));
}

void* dispatch_queue_create(const char* label, const void* attr) {
  struct queue* q = calloc(1, sizeof *q);

  q->o.magic = MAGIC;
  q->o.refs = 1;
  q->o.kind = attr == &dispatch_queue_attr_concurrent ? K_CONCURRENT : K_SERIAL;

  if (label) {
    q->label = malloc(strlen(label) + 1);
    strcpy(q->label, label);
  }

  return q;
}

void* dispatch_queue_create_with_target(const char* label, const void* attr, void* target) {
  (void)target;
  return dispatch_queue_create(label, attr);
}

const void* dispatch_queue_attr_make_with_qos_class(const void* attr, int qos, int relative) {
  (void)qos;
  (void)relative;
  return attr;
}

const char* dispatch_queue_get_label(void* q) {
  return q && ((struct queue*)q)->label ? ((struct queue*)q)->label : "";
}

void* dispatch_get_global_queue(long identifier, unsigned long flags) {
  (void)flags;
  /* priorities: high 2, default 0, low -2, background -32768 (and the QoS classes, which count as default) */
  return &global_queues[identifier == 2 ? 0 : identifier == -2 ? 2 : identifier == -32768 ? 3 : 1];
}

void dispatch_set_target_queue(void* obj, void* q) {
  (void)obj;
  (void)q;
}

void dispatch_retain(void* obj) {
  __atomic_add_fetch(&((struct obj*)obj)->refs, 1, SEQ);
}

void dispatch_release(void* obj) {
  struct obj* o = obj;

  if (__atomic_sub_fetch(&o->refs, 1, SEQ) != 0)
    return;

  if (o->kind == K_SERIAL || o->kind == K_CONCURRENT) {
    struct queue* q = obj;

    if (q->scheduled) /* work is still queued: keep the queue for the drain */
      return;
    free(q->label);
  }

  o->magic = 0;
  free(o);
}

/* ---- async and sync ---- */
static struct item* block_item(void* blk) {
  struct item* it = new_item(run_block0, _Block_copy(blk));

  it->copied = 1;
  return it;
}

void dispatch_async_f(void* q, void* ctx, void (*fn)(void*)) {
  queue_item(q, new_item(fn, ctx));
}

void dispatch_async(void* q, void* blk) {
  queue_item(q, block_item(blk));
}

void dispatch_sync_f(void* qp, void* ctx, void (*fn)(void*)) {
  struct queue* q = qp;

  if (q->o.kind != K_SERIAL) {
    fn(ctx);
    return;
  }

  emu_lock(&glock);
  int idle = !q->scheduled && !q->head;

  if (idle)
    q->scheduled = 1;
  emu_unlock(&glock);

  if (idle) {
    fn(ctx);
    drain(q); /* whatever was queued meanwhile, then the queue is idle again */
    return;
  }

  volatile int done = 0;
  struct item* it = new_item(fn, ctx);

  it->done = &done;
  queue_item(q, it);

  int b = 0;

  while (!__atomic_load_n(&done, ACQ)) {
    if (!b)
      b = blocking_begin();
    emu_fwait(&done, 0, NOTIMEOUT);
  }

  blocking_end(b);
}

void dispatch_sync(void* q, void* blk) {
  dispatch_sync_f(q, blk, run_block0);
}

/* ---- once ---- */
void dispatch_once_f(intptr_t* pred, void* ctx, void (*fn)(void*)) {
  intptr_t zero = 0;

  if (__atomic_load_n(pred, ACQ) == ONCE_DONE)
    return;

  if (__atomic_compare_exchange_n(pred, &zero, 1, 0, ACQ, __ATOMIC_RELAXED)) {
    fn(ctx);
    __atomic_store_n(pred, ONCE_DONE, REL);
    emu_fwake((volatile int*)pred, -1);
    return;
  }

  int b = blocking_begin();

  while (__atomic_load_n(pred, ACQ) != ONCE_DONE)
    emu_fwait((volatile int*)pred, 1, NOTIMEOUT);
  blocking_end(b);
}

void dispatch_once(intptr_t* pred, void* blk) {
  dispatch_once_f(pred, blk, run_block0);
}

/* ---- time ---- */
/* A dispatch_time_t is nanoseconds of the monotonic clock, or, with the top bit set, the negated nanoseconds of the
   real time (dispatch_walltime). With --fixed-clock the clocks stand still: gettimeofday is the clock that the
   timed waits of the C library follow, and it is a constant. A deadline is then the length of the wait, and a wait
   that is woken without its condition starts its interval again. A wait that the timeout ended is over. */
extern int emu_clock_ns(int id, uint64_t* ns);
extern unsigned long emu_wait_us(uint64_t ns);

#define WALL(t) ((int64_t)(t) < 0)
#define WALLTIME_NOW (~1ULL)

static uint64_t now_ns(int wall) {
  uint64_t ns;
  struct timeval tv;

  if (emu_clock_ns(wall ? 0 : 6, &ns) == 0)
    return ns;
  gettimeofday(&tv, 0);
  return ((uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec) * 1000ULL;
}

uint64_t dispatch_time(uint64_t when, int64_t delta) {
  if (when == FOREVER || delta == INT64_MAX)
    return FOREVER;

  if (WALL(when)) {
    int64_t ns = when == WALLTIME_NOW ? (int64_t)now_ns(1) : -(int64_t)when;

    ns += delta;
    return ns <= 1 ? FOREVER : (uint64_t)-ns;
  }

  uint64_t base = when ? when : now_ns(0);

  return delta < 0 && (uint64_t)-delta > base ? 1 : base + (uint64_t)delta;
}

/* A time of the real time, as seconds and nanoseconds since the epoch (the current time for a null TS). */
uint64_t dispatch_walltime(const long* ts, int64_t delta) {
  int64_t ns = ts ? (int64_t)ts[0] * 1000000000LL + ts[1] : (int64_t)now_ns(1);

  ns += delta;
  return ns <= 1 ? FOREVER : (uint64_t)-ns;
}

/* Microseconds until the deadline (0: passed), or NOTIMEOUT. */
static unsigned long until(uint64_t deadline) {
  if (deadline == FOREVER)
    return NOTIMEOUT;

  int wall = WALL(deadline);
  uint64_t now = now_ns(wall), end = wall ? (uint64_t)-(int64_t)deadline : deadline;

  return end > now ? emu_wait_us(end - now) : 0;
}

/* ---- groups ---- */
void* dispatch_group_create(void) {
  struct group* g = calloc(1, sizeof *g);

  g->o.magic = MAGIC;
  g->o.refs = 1;
  g->o.kind = K_GROUP;
  return g;
}

void dispatch_group_enter(void* g) {
  __atomic_add_fetch(&((struct group*)g)->count, 1, SEQ);
}

static void group_leave_internal(struct group* g) {
  if (__atomic_sub_fetch(&g->count, 1, SEQ) != 0)
    return;

  emu_fwake(&g->count, -1);
  emu_lock(&glock);
  struct item* list = g->notify;

  g->notify = 0;
  emu_unlock(&glock);

  while (list) {
    struct item* next = list->next;
    queue_item(list->target, list);
    list = next;
  }
}

void dispatch_group_leave(void* g) {
  group_leave_internal(g);
}

static void group_async_item(struct group* g, void* q, struct item* it) {
  dispatch_group_enter(g);
  it->grp = g;
  queue_item(q, it);
}

void dispatch_group_async(void* g, void* q, void* blk) {
  group_async_item(g, q, block_item(blk));
}

void dispatch_group_async_f(void* g, void* q, void* ctx, void (*fn)(void*)) {
  group_async_item(g, q, new_item(fn, ctx));
}

static long group_wait(struct group* g, uint64_t timeout, int* b) {
  for (;;) {
    int c = __atomic_load_n(&g->count, ACQ);

    if (c == 0)
      return 0;
    unsigned long us = until(timeout);

    if (us == 0)
      return 1;

    if (!*b)
      *b = blocking_begin();
    if (emu_fwait(&g->count, c, us) == 1)
      return __atomic_load_n(&g->count, ACQ) != 0;
  }
}

long dispatch_group_wait(void* gp, uint64_t timeout) {
  int b = 0;
  long r = group_wait(gp, timeout, &b);

  blocking_end(b);
  return r;
}

static void group_notify_item(struct group* g, void* q, struct item* it) {
  emu_lock(&glock);

  if (__atomic_load_n(&g->count, ACQ) != 0) {
    it->target = q;
    it->next = g->notify;
    g->notify = it;
    emu_unlock(&glock);
    return;
  }

  emu_unlock(&glock);
  queue_item(q, it);
}

void dispatch_group_notify(void* g, void* q, void* blk) {
  group_notify_item(g, q, block_item(blk));
}

void dispatch_group_notify_f(void* g, void* q, void* ctx, void (*fn)(void*)) {
  group_notify_item(g, q, new_item(fn, ctx));
}

/* ---- semaphores ---- */
void* dispatch_semaphore_create(long value) {
  if (value < 0)
    return 0;

  struct sema* s = calloc(1, sizeof *s);

  s->o.magic = MAGIC;
  s->o.refs = 1;
  s->o.kind = K_SEMAPHORE;
  s->value = (int)value;
  return s;
}

static long semaphore_wait(struct sema* s, uint64_t timeout, int* b) {
  for (;;) {
    int v = __atomic_load_n(&s->value, ACQ);

    if (v > 0) {
      if (__atomic_compare_exchange_n(&s->value, &v, v - 1, 0, ACQ, __ATOMIC_RELAXED))
        return 0;
      continue;
    }

    unsigned long us = until(timeout);

    if (us == 0)
      return 1;

    if (!*b)
      *b = blocking_begin();
    if (emu_fwait(&s->value, v, us) == 1 && __atomic_load_n(&s->value, ACQ) <= 0)
      return 1;
  }
}

long dispatch_semaphore_wait(void* sp, uint64_t timeout) {
  int b = 0;
  long r = semaphore_wait(sp, timeout, &b);

  blocking_end(b);
  return r;
}

long dispatch_semaphore_signal(void* sp) {
  struct sema* s = sp;

  __atomic_add_fetch(&s->value, 1, SEQ);
  emu_fwake(&s->value, 1);
  return 0;
}

/* ---- apply ---- */
struct apply {
  volatile int refs;       /* the caller and every helper that was queued */
  volatile int next;       /* the next index to hand out */
  volatile int finished;
  size_t count;
  void* blk;
  void (*fn)(void*, size_t);
  void* ctx;
};

static void apply_run(struct apply* a) {
  size_t i;

  while ((i = (size_t)__atomic_fetch_add(&a->next, 1, SEQ)) < a->count) {
    if (a->blk)
      ((block_fn1)block_invoke0(a->blk))(a->blk, i);
    else
      a->fn(a->ctx, i);

    if ((size_t)__atomic_add_fetch(&a->finished, 1, SEQ) == a->count)
      emu_fwake(&a->finished, -1);
  }
}

static void apply_drop(struct apply* a) {
  if (__atomic_sub_fetch(&a->refs, 1, SEQ) == 0)
    free(a);
}

static void apply_helper(void* p) {
  apply_run(p);
  apply_drop(p);
}

static void apply_all(size_t count, void* qp, void* blk, void (*fn)(void*, size_t), void* ctx) {
  struct queue* q = qp;

  if (!count)
    return;

  if (count == 1 || (q && q->o.kind == K_SERIAL)) {
    for (size_t i = 0; i < count; i++) {
      if (blk)
        ((block_fn1)block_invoke0(blk))(blk, i);
      else
        fn(ctx, i);
    }

    return;
  }

  struct apply* a = calloc(1, sizeof *a);
  size_t lim = (size_t)pool_limit(), helpers = count - 1 < lim - 1 ? count - 1 : lim - 1;

  a->refs = 1 + (int)helpers;
  a->count = count;
  a->blk = blk;
  a->fn = fn;
  a->ctx = ctx;

  for (size_t i = 0; i < helpers; i++)
    pool_push(new_item(apply_helper, a));
  apply_run(a);

  /* The helpers that still run an index of ours: wait for them, then the block and its context may go. */
  int b = 0;

  for (;;) {
    int f = __atomic_load_n(&a->finished, ACQ);

    if ((size_t)f == count)
      break;
    if (!b)
      b = blocking_begin();
    emu_fwait(&a->finished, (unsigned)f, NOTIMEOUT);
  }

  blocking_end(b);

  apply_drop(a);
}

void dispatch_apply(size_t count, void* q, void* blk) {
  apply_all(count, q, blk, 0, 0);
}

void dispatch_apply_f(size_t count, void* q, void* ctx, void (*fn)(void*, size_t)) {
  apply_all(count, q, 0, fn, ctx);
}
