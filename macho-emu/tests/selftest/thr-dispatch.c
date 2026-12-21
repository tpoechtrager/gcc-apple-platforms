// libdispatch of the C library (libc/dispatch.c): dispatch_once, dispatch_apply, groups, serial and concurrent
// queues, semaphores and timeouts, with many pool threads. Exit code 0 when all checks pass, else the number of the
// first failed check. Needs -fblocks.
#include <dispatch/dispatch.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* The iOS 4.2 SDK (armv6) has no QoS classes and no names for the queue attributes. */
#ifndef QOS_CLASS_DEFAULT
#define QOS_CLASS_DEFAULT 0 /* DISPATCH_QUEUE_PRIORITY_DEFAULT */
#endif
#ifndef DISPATCH_QUEUE_SERIAL
#define DISPATCH_QUEUE_SERIAL NULL
#endif
#ifndef DISPATCH_QUEUE_CONCURRENT
extern char _dispatch_queue_attr_concurrent[];
#define DISPATCH_QUEUE_CONCURRENT ((dispatch_queue_attr_t)_dispatch_queue_attr_concurrent)
#endif

static int check_no;
#define CHECK(c)            \
  do {                      \
    check_no++;             \
    if (!(c)) {             \
      printf("check %d failed: %s\n", check_no, #c); \
      return check_no;      \
    }                       \
  } while (0)

static dispatch_once_t once_pred;
static atomic_int once_runs;
static void once_body(void* ctx) {
  (void)ctx;
  usleep(1000);
  atomic_fetch_add(&once_runs, 1);
}

static void set_three(void* p) {
  *(int*)p = 3;
}

static atomic_int in_flight, max_in_flight, serial_next, serial_bad;
static int serial_order[300];

int main(void) {
  const char* rs = getenv("ROUNDS");
  int rounds = rs ? atoi(rs) : 1000;

  // dispatch_apply: every index once, from several threads; the caller takes part.
  {
    static atomic_int hits[4096];
    __block atomic_long sum = 0;
    dispatch_queue_t gq = dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0);
    dispatch_apply((size_t)rounds, gq, ^(size_t i) {
      atomic_fetch_add(&hits[i % 4096], 1);
      atomic_fetch_add(&sum, (long)i);
    });
    long total = 0;
    for (int i = 0; i < 4096; i++)
      total += hits[i];
    CHECK(total == rounds);
    CHECK(sum == (long)rounds * (rounds - 1) / 2);
    dispatch_apply(0, gq, ^(size_t i) { (void)i; abort(); });
  }

  // dispatch_once: one run, and every caller sees its result.
  {
    dispatch_queue_t gq = dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0);
    __block atomic_int bad = 0;
    dispatch_apply(32, gq, ^(size_t i) {
      (void)i;
      dispatch_once_f(&once_pred, 0, once_body);
      if (atomic_load(&once_runs) != 1)
        atomic_fetch_add(&bad, 1);
    });
    CHECK(atomic_load(&once_runs) == 1 && bad == 0);
    static dispatch_once_t block_pred;
    __block int block_runs = 0;
    for (int i = 0; i < 3; i++)
      dispatch_once(&block_pred, ^{ block_runs++; });
    CHECK(block_runs == 1);
  }

  // A group of tasks on a concurrent and on the global queue, then a notification on a serial queue.
  {
    dispatch_group_t g = dispatch_group_create();
    dispatch_queue_t cq = dispatch_queue_create("test.concurrent", DISPATCH_QUEUE_CONCURRENT);
    dispatch_queue_t sq = dispatch_queue_create("test.serial", DISPATCH_QUEUE_SERIAL);
    __block atomic_int done = 0;
    for (int i = 0; i < 100; i++) {
      dispatch_group_async(g, i % 2 ? cq : dispatch_get_global_queue(0, 0), ^{
        usleep(200);
        atomic_fetch_add(&done, 1);
      });
    }
    CHECK(dispatch_group_wait(g, DISPATCH_TIME_FOREVER) == 0);
    CHECK(atomic_load(&done) == 100);
    dispatch_semaphore_t s = dispatch_semaphore_create(0);
    __block int notified = 0;
    dispatch_group_notify(g, sq, ^{
      notified = 1;
      dispatch_semaphore_signal(s);
    });
    CHECK(dispatch_semaphore_wait(s, DISPATCH_TIME_FOREVER) == 0 && notified == 1);

    // A group that is entered and left by hand, and a notification registered while it is busy.
    dispatch_group_enter(g);
    notified = 0;
    dispatch_group_notify(g, sq, ^{
      notified = 2;
      dispatch_semaphore_signal(s);
    });
    CHECK(dispatch_group_wait(g, dispatch_time(DISPATCH_TIME_NOW, 20 * NSEC_PER_MSEC)) != 0);
    CHECK(notified == 0);
    dispatch_group_leave(g);
    CHECK(dispatch_semaphore_wait(s, DISPATCH_TIME_FOREVER) == 0 && notified == 2);
    CHECK(dispatch_group_wait(g, DISPATCH_TIME_NOW) == 0);
    dispatch_release(g);
    dispatch_release(cq);
    dispatch_release(sq);
    dispatch_release(s);
  }

  // A serial queue runs its work one at a time and in order, and dispatch_sync waits for the earlier work.
  {
    dispatch_queue_t sq = dispatch_queue_create("test.order", 0);
    dispatch_group_t g = dispatch_group_create();
    for (int i = 0; i < 300; i++) {
      dispatch_group_async(g, sq, ^{
        int n = atomic_fetch_add(&in_flight, 1) + 1;
        if (n > atomic_load(&max_in_flight))
          atomic_store(&max_in_flight, n);
        if (i % 7 == 0)
          usleep(50);
        serial_order[serial_next++] = i;
        atomic_fetch_sub(&in_flight, 1);
      });
    }
    __block int after = 0;
    dispatch_sync(sq, ^{ after = serial_next; });
    CHECK(after == 300);
    CHECK(dispatch_group_wait(g, DISPATCH_TIME_FOREVER) == 0);
    for (int i = 0; i < 300; i++)
      if (serial_order[i] != i)
        serial_bad++;
    CHECK(serial_bad == 0);
    CHECK(atomic_load(&max_in_flight) == 1);
    // dispatch_sync on an idle queue and on a concurrent queue gives the result at once.
    __block int x = 0;
    dispatch_sync(sq, ^{ x = 1; });
    CHECK(x == 1);
    dispatch_queue_t cq = dispatch_queue_create("test.c", DISPATCH_QUEUE_CONCURRENT);
    dispatch_sync(cq, ^{ x = 2; });
    CHECK(x == 2);
    dispatch_sync_f(sq, &x, set_three);
    CHECK(x == 3);
    dispatch_release(sq);
    dispatch_release(cq);
    dispatch_release(g);
  }

  // Nested work: an apply inside an async task, and a task that waits for another queue.
  {
    dispatch_queue_t gq = dispatch_get_global_queue(0, 0);
    dispatch_queue_t sq = dispatch_queue_create("test.nested", 0);
    dispatch_group_t g = dispatch_group_create();
    __block atomic_int cnt = 0;
    for (int t = 0; t < 8; t++) {
      dispatch_group_async(g, gq, ^{
        dispatch_apply(50, gq, ^(size_t i) {
          (void)i;
          atomic_fetch_add(&cnt, 1);
        });
        dispatch_sync(sq, ^{ atomic_fetch_add(&cnt, 1000); });
      });
    }
    CHECK(dispatch_group_wait(g, DISPATCH_TIME_FOREVER) == 0);
    CHECK(atomic_load(&cnt) == 8 * 50 + 8 * 1000);
    dispatch_release(sq);
    dispatch_release(g);
  }

  // Many tasks that block: the pool grows and every task finishes; the semaphore used as a lock keeps the count.
  {
    dispatch_queue_t gq = dispatch_get_global_queue(0, 0);
    dispatch_group_t g = dispatch_group_create();
    dispatch_semaphore_t lock = dispatch_semaphore_create(1);
    __block int guarded = 0;
    for (int i = 0; i < 64; i++) {
      dispatch_group_async(g, gq, ^{
        usleep(500);
        dispatch_semaphore_wait(lock, DISPATCH_TIME_FOREVER);
        int v = guarded;
        usleep(10);
        guarded = v + 1;
        dispatch_semaphore_signal(lock);
      });
    }
    CHECK(dispatch_group_wait(g, DISPATCH_TIME_FOREVER) == 0);
    CHECK(guarded == 64);
    dispatch_semaphore_t never = dispatch_semaphore_create(0);
    CHECK(dispatch_semaphore_wait(never, DISPATCH_TIME_NOW) != 0);
    CHECK(dispatch_semaphore_wait(never, dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_MSEC)) != 0);
    dispatch_release(g);
    dispatch_release(lock);
    dispatch_release(never);
  }

  printf("dispatch: done\n");
  return 0;
}
