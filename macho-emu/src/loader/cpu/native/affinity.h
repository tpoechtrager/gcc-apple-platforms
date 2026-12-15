#pragma once

#ifdef __linux__
#include <sched.h>
#include <sys/utsname.h>
#include <cstring>

namespace native {

// On WSL2, waking another virtual CPU for every guest syscall is expensive.
// The helper waits for our reply, so both processes can share one CPU.
class RunnerAffinity {
public:
  RunnerAffinity() {
    utsname host;
    if (uname(&host) != 0 || !std::strstr(host.release, "WSL2")) {
      return;
    }

    int cpu = sched_getcpu();
    if (cpu < 0 || cpu >= CPU_SETSIZE ||
        sched_getaffinity(0, sizeof(original), &original) != 0 ||
        !CPU_ISSET(cpu, &original) || CPU_COUNT(&original) == 1) {
      return;
    }

    CPU_ZERO(&single);
    CPU_SET(cpu, &single);

    if (apply(single)) {
      current() = this;
    }
  }

  ~RunnerAffinity() {
    if (current() == this) {
      current() = nullptr;
      apply(original);
    }
  }

  // A program launched by the guest may use multiple threads. Let it
  // inherit the caller's CPU set, including any taskset restrictions.
  class ForSpawn {
  public:
    ForSpawn() : runner(current()) {
      if (runner) {
        apply(runner->original);
      }
    }

    ~ForSpawn() {
      if (runner) {
        apply(runner->single);
      }
    }

  private:
    RunnerAffinity* runner;
  };

private:
  static RunnerAffinity*& current() {
    static thread_local RunnerAffinity* active = nullptr;
    return active;
  }

  static bool apply(const cpu_set_t& mask) {
    return sched_setaffinity(0, sizeof(mask), &mask) == 0;
  }

  cpu_set_t original, single;
};

} // namespace native
#endif
