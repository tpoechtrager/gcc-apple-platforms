/* The clocks and the number of CPUs that the loader reports (src/loader/syscalls/clock.cpp). With --native and
   real threads the helper answers emu_clock itself, so a reading costs no round trip to the loader. */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define NOTIMEOUT ((unsigned long)-1)

extern uint64_t emu_clock(long kind);     /* 0 real time, 1 monotonic, 2 process CPU time, 3 thread CPU time */
extern long emu_host_info(long what);     /* 0 number of CPUs, 1 --fixed-clock */

/* --fixed-clock: the clocks stand still, as they did before the loader had real ones. The callers keep their own
   code for it. Known after the first call; two threads that ask at once get the same answer. */
int emu_fixed_clock(void) {
  static volatile int fixed = -1;
  int f = fixed;

  if (f < 0) {
    f = emu_host_info(1) != 0;
    fixed = f;
  }

  return f;
}

/* The time of the clock ID of Darwin's <time.h> in nanoseconds. Returns 0 on success, 1 with --fixed-clock and -1
   for another clock (errno is EINVAL). The tick of every clock is a nanosecond (mach_timebase_info is 1/1). */
int emu_clock_ns(int id, uint64_t* ns) {
  long kind;

  if (emu_fixed_clock())
    return 1;

  switch (id) {
    case 0: /* CLOCK_REALTIME */
      kind = 0;
      break;
    case 4:  /* CLOCK_MONOTONIC_RAW */
    case 5:  /* CLOCK_MONOTONIC_RAW_APPROX */
    case 6:  /* CLOCK_MONOTONIC */
    case 8:  /* CLOCK_UPTIME_RAW */
    case 9:  /* CLOCK_UPTIME_RAW_APPROX */
      kind = 1;
      break;
    case 12: /* CLOCK_PROCESS_CPUTIME_ID */
      kind = 2;
      break;
    case 16: /* CLOCK_THREAD_CPUTIME_ID */
      kind = 3;
      break;
    default:
      errno = EINVAL;
      return -1;
  }

  *ns = emu_clock(kind);
  return 0;
}

/* NS nanoseconds as the microseconds of emu_fwait, rounded up. A 32-bit word cannot hold more than about 35
   minutes: a longer wait has no timeout. */
unsigned long emu_wait_us(uint64_t ns) {
  uint64_t us = ns / 1000 + (ns % 1000 != 0);

  if (sizeof(long) == 4 && us > 0x7ffffff0u)
    return NOTIMEOUT;
  return (unsigned long)us;
}

/* The CPUs that the program may use: more than one only with --native and real threads. */
int emu_cpu_count(void) {
  static volatile int cpus;
  int n = cpus;

  if (!n) {
    long c = emu_host_info(0);

    n = c > 0 ? (int)c : 1;
    cpus = n;
  }

  return n;
}

/* The answer of sysctlbyname and sysctl for the names that count CPUs. 1: not such a name. */
static int cpu_name(const char* name) {
  static const char* const names[] = {"hw.ncpu",           "hw.activecpu",         "hw.availcpu",
                                      "hw.logicalcpu",     "hw.logicalcpu_max",    "hw.physicalcpu",
                                      "hw.physicalcpu_max", "hw.perflevel0.logicalcpu",
                                      "hw.perflevel0.physicalcpu", "hw.perflevel0.logicalcpu_max",
                                      "hw.perflevel0.physicalcpu_max"};

  for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
    const char* a = names[i];
    const char* b = name;

    while (*a && *a == *b) {
      a++;
      b++;
    }

    if (!*a && !*b)
      return 0;
  }

  return 1;
}

static int put_int(int v, void* oldp, size_t* oldlenp) {
  if (!oldlenp) {
    errno = EFAULT;
    return -1;
  }

  if (oldp) {
    if (*oldlenp < sizeof(int)) {
      errno = ENOMEM;
      return -1;
    }

    *(int*)oldp = v;
  }

  *oldlenp = sizeof(int);
  return 0;
}

int sysctlbyname(const char* name, void* oldp, size_t* oldlenp, void* newp, size_t newlen) {
  (void)newlen;

  if (newp) {
    errno = EPERM;
    return -1;
  }

  if (!cpu_name(name))
    return put_int(emu_cpu_count(), oldp, oldlenp);
  if (!strcmp(name, "hw.nperflevels"))
    return put_int(1, oldp, oldlenp);
  errno = ENOENT;
  return -1;
}

/* hw.ncpu (CTL_HW, HW_NCPU) and hw.availcpu (HW_AVAILCPU). */
int sysctl(int* name, unsigned namelen, void* oldp, size_t* oldlenp, void* newp, size_t newlen) {
  (void)newlen;

  if (namelen == 2 && name[0] == 6 && (name[1] == 3 || name[1] == 25) && !newp)
    return put_int(emu_cpu_count(), oldp, oldlenp);
  errno = ENOSYS;
  return -1;
}

/* _SC_NPROCESSORS_CONF (57) and _SC_NPROCESSORS_ONLN (58) count the CPUs. The other names have the value 1 as
   before. */
long sysconf(int n) {
  return n == 57 || n == 58 ? emu_cpu_count() : 1;
}
