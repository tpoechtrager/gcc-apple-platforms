#include <stdint.h>
#include <math.h>
#include <fenv.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>

extern int emu_info(uintptr_t, void*, unsigned);

static double host_math(unsigned op, double x, double y) {
  double pair[] = {x, y};
  emu_info(op, pair, 9);
  return pair[0];
}

#define UNARY(name, op)                                                                            \
  double name(double x) {                                                                          \
    return host_math(op, x, 0);                                                                    \
  }
UNARY(acos, 0)
UNARY(asin, 1)
UNARY(atan, 2)
UNARY(cos, 3)
UNARY(cosh, 4)
UNARY(erf, 5)
UNARY(log1p, 6)
UNARY(sinh, 7)
UNARY(tan, 8)
UNARY(tanh, 9)

double atan2(double x, double y) {
  return host_math(10, x, y);
}

float log2f(float x) {
  return log2(x);
}

double logb(double x) {
  if (!isfinite(x))
    return fabs(x);

  return x == 0 ? -INFINITY : (double)ilogb(x);
}

double round(double x) {
  double i = trunc(x);
  return fabs(x - i) >= 0.5 ? i + copysign(1., x) : i;
}

long lround(double x) {
  return (long)round(x);
}

// Floating-point status flags are not exposed by the runtime.
int feclearexcept(int flags) {
  (void)flags;
  return 0;
}

int fetestexcept(int flags) {
  (void)flags;
  return 0;
}

struct tm* gmtime_r(const time_t* stamp, struct tm* t) {
  int64_t seconds = *stamp;
  int v[8];
  int e = emu_info((uintptr_t)&seconds, v, 10);

  if (e) {
    errno = e;
    return NULL;
  }

  memset(t, 0, sizeof *t);
  t->tm_sec = v[0];
  t->tm_min = v[1];
  t->tm_hour = v[2];
  t->tm_mday = v[3];
  t->tm_mon = v[4];
  t->tm_year = v[5];
  t->tm_wday = v[6];
  t->tm_yday = v[7];
  t->tm_zone = "UTC";
  return t;
}

struct tm* gmtime(const time_t* stamp) {
  static struct tm result;
  return gmtime_r(stamp, &result);
}

struct tm* localtime_r(const time_t* stamp, struct tm* t) {
  return gmtime_r(stamp, t);
}

struct tm* localtime(const time_t* stamp) {
  return gmtime(stamp);
}

char* asctime_r(const struct tm* t, char* buf) {
  static const char day[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char mon[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

  if ((unsigned)t->tm_wday > 6 || (unsigned)t->tm_mon > 11) {
    errno = EOVERFLOW;
    return NULL;
  }
  snprintf(buf, 26, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n", day[t->tm_wday], mon[t->tm_mon], t->tm_mday,
           t->tm_hour, t->tm_min, t->tm_sec, 1900 + t->tm_year);
  return buf;
}

char* asctime(const struct tm* t) {
  static char buf[26];
  return asctime_r(t, buf);
}

extern int emu_clock_ns(int id, uint64_t* ns);

int gettimeofday(struct timeval* tv, void* zone) {
  uint64_t ns = 0;
  (void)zone;

  if (!tv)
    return 0;
  emu_clock_ns(0, &ns);
  tv->tv_sec = (long)(ns / 1000000000u);
  tv->tv_usec = (int)(ns % 1000000000u / 1000);
  return 0;
}

// Default rounding mode, ties to even.
double rint(double x) {
  if (!isfinite(x) || fabs(x) >= 0x1p52)
    return x;
  double i = trunc(x), f = fabs(x - i);

  if (f > 0.5 || (f == 0.5 && ((int64_t)i & 1)))
    i += copysign(1., x);
  return i;
}
