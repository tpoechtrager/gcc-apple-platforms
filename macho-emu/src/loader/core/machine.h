
// One program run: architecture setup, the stack, the process and file system calls, faults.
#pragma once
#include "syscalls/syscalls.h"
#include "cpu/cpu.h"
#include "macho/loader.h"
#include "core/scheduler.h"
#include "driver/options.h"

class Machine : public CpuHandler {
public:
  explicit Machine(const Options& o) : args(o), sched(*this), calls(*this) {}

  int run(); // the exit status of the program; throws Fail

  void shutdown() { // the loader gives up: end the helper
    if (cpu_) {
      cpu_->shutdown();
    }
  }
  void interrupt(int intno) override;

  void syscallInsn() override {
    calls.dispatch();
  }

  // For the scheduler and the runners.
  Cpu& cpu() {
    return *cpu_;
  }

  Memory& mem() {
    return *cpu_;
  }

  const ArchInfo& arch() const {
    return *ai;
  }

  void setRet(int64_t v) {
    cpu_->setReg(R_RET, (uint64_t)v & ai->mask);
  }

  std::string where();

  const Options& options() const {
    return args;
  }

  int exitStatus = -1; // set by exit/abort

  // A host call that can block runs with the lock of the loader state released (real threads).
  struct HostWait {
    explicit HostWait(Machine& m) : m(m) {
      m.cpu().hostWait(true);
    }

    ~HostWait() {
      m.cpu().hostWait(false);
    }

    Machine& m;
  };

  // The trace log (--trace), or null: stderr or the file of --trace=FILE. The loader opens
  // the file itself; the guest never sees its descriptor.
  FILE* traceOut = nullptr;
  void openTrace();

private:
  friend class Syscalls;
  friend class Scheduler;
  Options args;
  const ArchInfo* ai = nullptr;
  std::unique_ptr<Cpu> cpu_;
  Scheduler sched;
  Syscalls calls;
  uint64_t heapNext = HEAP_BASE;
  double watchdogAt = 0; // wall clock time (seconds) at which the host timer ends the process

  uint64_t prepareProgram(const Bytes& image, const CpuModel& model);
  int execute(uint64_t entry);
  void armWatchdog();
  ArchKind selectArchitecture(const Bytes& image, const CpuModel& model);
  void setupArch(ArchKind k);

  uint64_t reg(Reg r) {
    return cpu_->reg(r);
  }

  void installProcessStubs(const SymMap& syms);
  uint64_t buildStack(const std::vector<std::string>& argv, const std::vector<std::string>& envp);
};
