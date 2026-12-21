
// The CPU runner interface. The backends share register roles and guest memory operations.
#pragma once
#include <memory>
#include "core/arch.h"
#include "cpu/memory.h"

// Registers by role; each runner maps them to its own register numbers per architecture.
enum Reg {
  R_PC,
  R_LR,
  R_SP,
  R_FP,
  R_NUM, // system call number (x16, r12, rax)
  R_A0,
  R_A1,
  R_A2,
  R_A3,
  R_A4,
  R_A5,  // arguments
  R_RET, // result
  R_CPSR // ARM32 only
};

struct Fault { // a CPU fault that ended a run
  int code;
  std::string text;
};

// What the CPU runner calls back.
class CpuHandler {
public:
  virtual ~CpuHandler() {}

  // A CPU exception or system call trap (svc: 2). Throws Fail to end the run; the runner passes it
  // on.
  virtual void interrupt(int intno) = 0;

  // The instruction `syscall` of x86_64.
  virtual void syscallInsn() {
    throw Fail(EXIT_INTERNAL, "syscallInsn");
  }
};

struct CpuOptions {
  std::string model; // processor model (--cpu), e.g. "max"
  bool checkAlign = false;
};

class Cpu : public Memory {
public:
  typedef void* Context;
  virtual uint64_t reg(Reg r) = 0;
  virtual void setReg(Reg r, uint64_t v) = 0;

  virtual uint64_t reg_raw_lr() {
    return reg(R_LR);
  }

  virtual void initState() = 0; // start state of the architecture: enable FP and SIMD and so on
  virtual void stop() = 0;      // end the current run() (from a handler)

  // Run from START until UNTIL, at most TIMEOUT_US microseconds (0: no limit) and COUNT
  // instructions (0: no limit). Returns false with F filled when a fault ended the run. A Fail of
  // the handler is rethrown.
  virtual bool run(uint64_t start, uint64_t until, uint64_t timeout_us, uint64_t count,
                   Fault& f) = 0;

  // arm64_32: the run stopped on a fetch from an address above 4 GB that has a mapped low half.
  virtual bool takeRestart(uint64_t& pc) {
    (void)pc;
    return false;
  }

  // Real threads (the native runner without --green-threads): every guest thread runs on a host thread.
  // The loader then does not schedule; runThreads serves the threads until the program ends.
  virtual bool realThreads() const {
    return false;
  }

  enum ThreadsResult { ProgramExit, AllThreadsEnded, TimeLimit };

  // Run the program from START. PROGRAM_EXIT: the program called exit or abort (Machine::exitStatus is set).
  virtual int runThreads(uint64_t start, uint64_t timeout_us) {
    (void)start;
    (void)timeout_us;
    throw Fail(EXIT_INTERNAL, "runThreads is not supported");
  }

  // Start a thread that runs at PC with stack pointer SP and the arguments A0 and A1. Returns a Darwin errno, 0
  // for success.
  virtual int spawnThread(uint64_t pc, uint64_t sp, uint64_t a0, uint64_t a1, uint64_t id) {
    (void)pc;
    (void)sp;
    (void)a0;
    (void)a1;
    (void)id;
    return 45;
  }

  virtual uint64_t threadId() const { // of the thread of the loader that handles a call; 0: not known
    return 0;
  }

  // Around a host call that can block: BEGIN releases the lock of the loader state, the call with BEGIN false
  // takes it again.
  virtual void hostWait(bool begin) {
    (void)begin;
  }

  virtual void shutdown() {} // end the helper, before an exec or when the loader gives up

  // Threads: save and restore the CPU state of a thread.
  virtual Context contextSave() {
    throw Fail(EXIT_INTERNAL, "contextSave is not supported");
  }

  virtual void contextRestore(Context) {
    throw Fail(EXIT_INTERNAL, "contextRestore is not supported");
  }

  virtual void contextFree(Context) {}
};

// Creates the Unicorn runner (unicorn/unicorn.cpp). Fails with EXIT_BAD_IMAGE when ARCH is not
// implemented yet.
std::unique_ptr<Cpu> makeUnicornCpu(ArchKind arch, const CpuOptions& o, CpuHandler* h);

// Creates the native runner (native/native.cpp): the program runs on the host CPU in a helper
// process. ARGV is the program and its arguments: the helper shows them in ps and takes the name of the program for
// its process name. The program is in the message when the host does not fit the architecture.
std::unique_ptr<Cpu> makeNativeCpu(ArchKind arch, const std::vector<std::string>& argv, CpuHandler* h,
                                   bool realThreads);
