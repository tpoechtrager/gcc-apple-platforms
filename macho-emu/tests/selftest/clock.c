/* The clocks and the timed waits. Without FIXED the clocks are real: a sleep of 100 ms moves each of them by about
   that much, the real time is close to the host's (NOW, seconds since the epoch) and a wait with a deadline of 200 ms
   returns after about 200 ms. With FIXED=1 (and --fixed-clock) they stand still as before: gettimeofday and time are
   0 and clock_gettime advances 1 microsecond for every reading. */
#include <dispatch/dispatch.h>
#include <errno.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef CLOCK_MONOTONIC /* the iOS 4.2 SDK has no clock_gettime */
typedef int clockid_t;
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 6
extern int clock_gettime(clockid_t, struct timespec *);
#endif

#define MS 1000000LL

static long long clk(clockid_t id)
{
  struct timespec t;
  if (clock_gettime(id, &t))
    return -1;
  return t.tv_sec * 1000000000LL + t.tv_nsec;
}

static long long tod(void)
{
  struct timeval tv;
  gettimeofday(&tv, 0);
  return tv.tv_sec * 1000000000LL + tv.tv_usec * 1000LL;
}

static int fail(const char *what, long long a, long long b)
{
  printf("clock: %s: %lld, %lld\n", what, a, b);
  return 1;
}

/* A time in nanoseconds that has to be about D after the start. */
static int moved(const char *what, long long t0, long long t1, long long lo, long long hi)
{
  long long d = t1 - t0;
  if (d < lo || d > hi)
    return fail(what, d, lo);
  return 0;
}

static struct timespec after(long long ns)
{
  long long t = clk(CLOCK_REALTIME) + ns;
  struct timespec ts = { (time_t) (t / 1000000000LL), (long) (t % 1000000000LL) };
  return ts;
}

int main(void)
{
  if (getenv("FIXED")) {
    long long a = clk(CLOCK_MONOTONIC), b = clk(CLOCK_MONOTONIC);
    struct timeval tv = { 1, 1 };
    gettimeofday(&tv, 0);
    if (tv.tv_sec || tv.tv_usec || time(0))
      return fail("gettimeofday or time is not 0", tv.tv_sec, tv.tv_usec);
    if (b - a != 1000)
      return fail("clock_gettime advances by", b - a, 1000);
    puts("clock: fixed ok");
    return 0;
  }

  long long now = atoll(getenv("NOW"));
  long long t = time(0), g = tod() / 1000000000LL, r = clk(CLOCK_REALTIME) / 1000000000LL;
  if (t < now - 120 || t > now + 120 || g < t - 1 || g > t + 1 || r < t - 1 || r > t + 1)
    return fail("the real time is not the host's", t, now);
  struct timeval tv;
  gettimeofday(&tv, 0);
  if (tv.tv_usec < 0 || tv.tv_usec > 999999)
    return fail("tv_usec", tv.tv_usec, 0);

  mach_timebase_info_data_t tb;
  mach_timebase_info(&tb);
  if (tb.numer != tb.denom)
    return fail("timebase", tb.numer, tb.denom);

  long long prev = clk(CLOCK_MONOTONIC);
  for (int i = 0; i < 1000; i++) {
    long long c = clk(CLOCK_MONOTONIC);
    if (c < prev)
      return fail("the monotonic clock went back", prev, c);
    prev = c;
  }

  long long m0 = clk(CLOCK_MONOTONIC), r0 = clk(CLOCK_REALTIME), g0 = tod();
  unsigned long long a0 = mach_absolute_time();
#ifdef CLOCK_UPTIME_RAW
  long long u0 = clk(CLOCK_UPTIME_RAW);
#endif
  usleep(100000);
  if (moved("monotonic after 100 ms", m0, clk(CLOCK_MONOTONIC), 95 * MS, 2000 * MS) ||
      moved("real time after 100 ms", r0, clk(CLOCK_REALTIME), 95 * MS, 2000 * MS) ||
      moved("gettimeofday after 100 ms", g0, tod(), 95 * MS, 2000 * MS) ||
      moved("mach_absolute_time after 100 ms", (long long) a0, (long long) mach_absolute_time(), 95 * MS, 2000 * MS))
    return 1;
#ifdef CLOCK_UPTIME_RAW
  if (moved("uptime after 100 ms", u0, clk(CLOCK_UPTIME_RAW), 95 * MS, 2000 * MS))
    return 1;
#endif

  pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
  pthread_cond_t c = PTHREAD_COND_INITIALIZER;
  pthread_mutex_lock(&m);
  struct timespec dl = after(200 * MS);
  m0 = clk(CLOCK_MONOTONIC);
  int e = pthread_cond_timedwait(&c, &m, &dl);
  long long m1 = clk(CLOCK_MONOTONIC);
  if (e != ETIMEDOUT || moved("pthread_cond_timedwait of 200 ms", m0, m1, 190 * MS, 2000 * MS))
    return fail("pthread_cond_timedwait returned", e, 0);
  dl = after(-1000 * MS); /* in the past: returns at once */
  m0 = clk(CLOCK_MONOTONIC);
  e = pthread_cond_timedwait(&c, &m, &dl);
  if (e != ETIMEDOUT || moved("pthread_cond_timedwait in the past", m0, clk(CLOCK_MONOTONIC), 0, 100 * MS))
    return 1;
  pthread_mutex_unlock(&m);

  dispatch_semaphore_t s = dispatch_semaphore_create(0);
  m0 = clk(CLOCK_MONOTONIC);
  e = (int) dispatch_semaphore_wait(s, dispatch_time(DISPATCH_TIME_NOW, 200 * MS));
  if (!e || moved("dispatch_semaphore_wait of 200 ms", m0, clk(CLOCK_MONOTONIC), 190 * MS, 2000 * MS))
    return fail("dispatch_semaphore_wait returned", e, 0);
  m0 = clk(CLOCK_MONOTONIC);
  e = (int) dispatch_semaphore_wait(s, dispatch_walltime(0, 200 * MS));
  if (!e || moved("dispatch_semaphore_wait with dispatch_walltime", m0, clk(CLOCK_MONOTONIC), 190 * MS, 2000 * MS))
    return fail("dispatch_semaphore_wait returned", e, 0);
  struct timespec w = after(200 * MS);
  m0 = clk(CLOCK_MONOTONIC);
  e = (int) dispatch_semaphore_wait(s, dispatch_walltime(&w, 0));
  if (!e || moved("dispatch_walltime of a timespec", m0, clk(CLOCK_MONOTONIC), 190 * MS, 2000 * MS))
    return fail("dispatch_semaphore_wait returned", e, 0);

  dispatch_group_t grp = dispatch_group_create();
  dispatch_group_enter(grp);
  m0 = clk(CLOCK_MONOTONIC);
  e = (int) dispatch_group_wait(grp, dispatch_time(DISPATCH_TIME_NOW, 200 * MS));
  if (!e || moved("dispatch_group_wait of 200 ms", m0, clk(CLOCK_MONOTONIC), 190 * MS, 2000 * MS))
    return fail("dispatch_group_wait returned", e, 0);
  puts("clock: ok");
  return 0;
}
