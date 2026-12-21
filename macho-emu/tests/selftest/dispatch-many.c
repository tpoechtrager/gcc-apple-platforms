/* The pool of libdispatch: dispatch_apply with many iterations, and tasks that block in a semaphore until all of
   them have started (the pool must grow past its number of CPUs when its workers block). N tasks, default 64.
   No blocks: the _f functions. */
#include <dispatch/dispatch.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define ITER 10000
static atomic_long sum, running, max_running;
static atomic_int arrived;
static dispatch_semaphore_t all_here;

static void iteration(void *ctx, size_t i)
{
  (void) ctx;
  long r = atomic_fetch_add(&running, 1) + 1, m = atomic_load(&max_running);
  while (r > m && !atomic_compare_exchange_weak(&max_running, &m, r))
    ;
  atomic_fetch_add(&sum, (long) i);
  if (i % 1000 == 0)
    usleep(1000); /* some of the iterations overlap */
  atomic_fetch_sub(&running, 1);
}

static atomic_int released;

static void blocker(void *ctx)
{
  long n = (long) ctx;
  if (atomic_fetch_add(&arrived, 1) + 1 == n)
    dispatch_semaphore_signal(all_here); /* the last one to arrive lets the first one go */
  dispatch_semaphore_wait(all_here, DISPATCH_TIME_FOREVER);
  dispatch_semaphore_signal(all_here);
  atomic_fetch_add(&released, 1);
}

int main(void)
{
  const char *e = getenv("N");
  long n = e ? atol(e) : 64;
  dispatch_queue_t q = dispatch_get_global_queue(0, 0);

  dispatch_apply_f(ITER, q, 0, iteration);
  if (atomic_load(&sum) != (long) ITER * (ITER - 1) / 2) {
    printf("dispatch_apply: sum %ld\n", atomic_load(&sum));
    return 1;
  }
  printf("dispatch_apply: %d iterations, at most %ld at once\n", ITER, atomic_load(&max_running));

  all_here = dispatch_semaphore_create(0);
  dispatch_group_t g = dispatch_group_create();
  for (long i = 0; i < n; i++)
    dispatch_group_async_f(g, q, (void *) n, blocker);
  if (dispatch_group_wait(g, dispatch_time(DISPATCH_TIME_NOW, 60LL * 1000000000LL))) {
    printf("%d of %ld blocking tasks ran: the pool did not grow\n", atomic_load(&arrived), n);
    return 2;
  }
  if (atomic_load(&released) != n)
    return 3;
  printf("dispatch-many: %ld blocking tasks ok\n", n);
  return 0;
}
