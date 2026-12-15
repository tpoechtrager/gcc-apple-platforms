#include "core/machine.h"
#include <chrono>

static double nowS() {
  using namespace std::chrono;
  return duration<double>(system_clock::now().time_since_epoch()).count();
}

int Machine::execute(uint64_t entry) {
  const Options& a = args;

  // Execution ends only through exit/abort, a fault, the end of the last thread or the time limit.
  uint64_t until = ai->reg64 ? ~0ull - 15 : 0xfffffff0ull;
  double t0 = nowS(), wall = a.timeout > 0 ? t0 + a.timeout : 0;
  uint64_t used = 0, start = entry;
  bool extend = false;

  auto limit = [&]() {
    return Fail(EXIT_TIMEOUT, fmt("time or instruction limit reached after %.1fs, %s", nowS() - t0,
                                  where().c_str()));
  };

  for (;;) {
    // Single-threaded runs avoid Unicorn's instruction counter. When a slice
    // ends in non-reentrant libc code, poll again after a short extension.
    uint64_t count = 0;

    if (sched.multi()) {
      count = extend ? 200 : (uint64_t)a.slice;
    }

    if (a.maxInsns) {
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
