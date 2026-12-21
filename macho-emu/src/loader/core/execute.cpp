#include "core/machine.h"
#include <chrono>
#include <csignal>
#include <sys/time.h>
#include <unistd.h>

static double nowS() {
  using namespace std::chrono;
  return duration<double>(system_clock::now().time_since_epoch()).count();
}

// --timeout is checked between the runs of the CPU and enforced inside a run by the CPU backend. Neither
// helps while the loader itself waits in a host call (a read from a pipe or terminal, waitpid), so
// a host timer ends the process a little later. It only runs the signal-safe part of the report.
static void onWatchdog(int) {
  static const char msg[] = "emu-run: time limit reached while the loader waited in a host call\n";

  ssize_t n = write(2, msg, sizeof msg - 1);

  (void)n;
  _exit(EXIT_TIMEOUT);
}

// The timer does not survive a fork: a forked guest process arms it again.
void Machine::armWatchdog() {
  if (watchdogAt <= 0) {
    return;
  }

  struct sigaction sa;
  sa.sa_handler = onWatchdog;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGALRM, &sa, nullptr);

  double left = watchdogAt - nowS();
  itimerval tv = {{0, 0}, {(time_t)left, (suseconds_t)((left - (time_t)left) * 1e6)}};

  if (left <= 0) {
    tv.it_value = {0, 1};
  }

  setitimer(ITIMER_REAL, &tv, nullptr);
}

int Machine::execute(uint64_t entry) {
  const Options& a = args;

  // Execution ends only through exit/abort, a fault, the end of the last thread or the time limit.
  uint64_t until = ai->reg64 ? ~0ull - 15 : 0xfffffff0ull;
  double t0 = nowS(), wall = a.timeout > 0 ? t0 + a.timeout : 0;
  uint64_t used = 0, start = entry;
  bool extend = false;

  if (wall) {
    watchdogAt = wall + 1.0; // the normal checks get a second to end the run first
    armWatchdog();
  }

  auto limit = [&]() {
    return Fail(EXIT_TIMEOUT, fmt("time or instruction limit reached after %.1fs, %s", nowS() - t0,
                                  where().c_str()));
  };

  if (cpu_->realThreads()) { // every guest thread runs on a host thread: nothing to schedule
    uint64_t left = 0;

    if (wall) {
      double s = (wall - nowS()) * 1000000;
      left = s > 1 ? (uint64_t)s : 1;
    }

    int r = cpu_->runThreads(entry, left);

    if (exitStatus >= 0) {
      return exitStatus;
    }

    if (r == Cpu::AllThreadsEnded) {
      return 0;
    }

    throw Fail(EXIT_TIMEOUT, fmt("time limit reached after %.1fs", nowS() - t0));
  }

  for (;;) {
    // Single-threaded runs avoid Unicorn's instruction counter. When a slice
    // ends in non-reentrant libc code, poll again after a short extension.
    uint64_t count = 0;

    if (sched.multi()) {
      // The native runner reads COUNT as a time slice in microseconds.
      if (a.native) {
        count = extend ? std::max(a.sliceUs / 10, 50) : a.sliceUs;
      } else {
        count = extend ? 200 : (uint64_t)a.slice;
      }
    }

    if (a.maxInsns && !a.native) {
      if (used >= a.maxInsns) {
        throw limit();
      }

      count = count ? std::min(count, a.maxInsns - used) : a.maxInsns - used;
    }

    uint64_t timeout = 0;
    if (wall) {
      double left = (wall - nowS()) * 1000000;

      if (left <= 0) {
        throw limit();
      }

      timeout = (uint64_t)left;
    }

    sched.clearFlags();
    extend = false;
    Fault f;

    if (!cpu_->run(start, until, timeout, count, f)) {
      uint64_t pc;

      if (cpu_->takeRestart(pc)) {
        start = pc;
        continue;
      }

      throw Fail(f.code, f.text + ", " + where());
    }

    if (exitStatus >= 0) {
      break;
    }

    used += count;
    uint64_t pc = reg(R_PC); // with the Thumb bit on ARM32

    if (!sched.afterRun(pc, start, extend)) {
      break; // the time or instruction limit of a single thread
    }
  }

  if (exitStatus < 0) {
    throw limit();
  }

  return exitStatus;
}
