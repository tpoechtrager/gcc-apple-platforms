// The clocks and the host information of the guest: Call::Clock and Call::HostInfo.
#include "core/machine.h"
#include "host.h"
#include <ctime>
#ifdef __linux__
#include <sched.h>
#endif

// Call::Clock(kind): the time of a host clock in nanoseconds. KIND is 0 for the real time, 1 for the monotonic
// clock, 2 for the CPU time of the process and 3 for that of the thread (the numbers of Linux). The real time
// and the monotonic clock include the time that the scheduler skipped when all green threads waited for a
// timeout. A 32-bit guest gets the high word in the second argument register, as lseek does.
void Syscalls::sysClock(uint64_t kind) {
  clockid_t id;
  bool skewed = false;

  switch (kind) {
    case 0:
      id = CLOCK_REALTIME;
      skewed = true;
      break;
    case 1:
      id = CLOCK_MONOTONIC;
      skewed = true;
      break;
    case 2:
      id = CLOCK_PROCESS_CPUTIME_ID;
      break;
    default:
      id = CLOCK_THREAD_CPUTIME_ID;
      break;
  }

  timespec ts;

  if (clock_gettime(id, &ts) != 0) {
    machine.setRet(0);
    return;
  }

  uint64_t ns = (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;

  if (skewed) {
    ns += (uint64_t)(machine.sched.virtualSkew() * 1e9);
  }

  if (machine.arch().reg64) {
    machine.setRet((int64_t)ns);
  } else {
    machine.setRet((int64_t)(ns & 0xffffffffull));
    machine.cpu().setReg(R_A1, ns >> 32);
  }
}

// Call::HostInfo(what): 0 the number of CPUs, 1 whether --fixed-clock is set.
// The number of CPUs is that of the host threads that the program may run on: the CPUs of the loader (its
// affinity) with real threads, else 1.
void Syscalls::sysHostInfo(uint64_t what) {
  if (what == 1) {
    machine.setRet(machine.options().fixedClock ? 1 : 0);
    return;
  }

  int cpus = 1;
#ifdef __linux__
  cpu_set_t set;

  if (machine.cpu().realThreads() && sched_getaffinity(0, sizeof set, &set) == 0 && CPU_COUNT(&set) > 0) {
    cpus = CPU_COUNT(&set);
  }
#endif
  machine.setRet(cpus);
}
