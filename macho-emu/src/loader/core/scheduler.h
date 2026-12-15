
// The thread scheduler. All guest threads take turns on the one
// emulated CPU: a thread runs for a slice of instructions (Options::slice) or until it blocks,
// yields or ends. A thread is not preempted inside the part of the C library that is not reentrant
// (section __emulibc). When every thread waits, the virtual clock jumps to the earliest timeout;
// when none has a timeout the program is deadlocked (exit 122). The scheduler only uses the
// architecture neutral interface of Cpu (register roles, context_*).
#pragma once
#include "syscalls/abi.h"
#include <map>
#include <vector>
#include "cpu/cpu.h"

class Machine;

class Scheduler {
public:
  explicit Scheduler(Machine& m) : m(m) {}

  ~Scheduler();
  Scheduler(const Scheduler&) = delete;
  Scheduler& operator=(const Scheduler&) = delete;

  // Called once before the run: where the C library keeps the number of the running thread
  // (emu_thread_current), the part of it that is never preempted (section __emulibc), the clrex
  // page. LIB_IMG is the image of the C library (or of the static program), TSYMS its symbols.
  void setup(const SymMap& tsyms, const Bytes& lib_img);

  static bool isThreadCall(uint64_t num) {
    return num >= guest::Call::ThreadCreate && num <= guest::Call::ThreadExit;
  }

  // A blocking call receives its result when the scheduler resumes the thread.
  void syscall(uint64_t num, uint64_t r0, uint64_t r1);

  bool multi() const {
    return order.size() > 1;
  }

  void clearFlags() {
    switch_ = rearm = false;
  } // before each emu_start

  // After a run that ended without exit(): decide what runs next. Returns true to go on, with START
  // the address; false when the time or instruction limit of a single thread ended the run (or
  // every thread ended: then Machine::exitStatus is 0).
  bool afterRun(uint64_t pc, uint64_t& start, bool& extend);
  std::string whereSuffix() const; // " (thread N)"

  uint64_t currentId() const {
    return cur ? cur->id : 1;
  } // the number of the running thread (1 for the main thread)

private:
  enum State { READY, BLOCKED, DONE };

  struct Thread {
    uint64_t id;
    uint64_t entry = 0, fn = 0, arg = 0, stack = 0, size = 0;
    Cpu::Context ctx = nullptr; // saved state; null while running or before the first run
    State state = READY;
    uint64_t key = 0; // address it waits on
    bool hasDeadline = false;
    double deadline = 0; // virtual time of its timeout
    uint64_t seq = 0;    // order of blocking: the wakeup order
    bool hasRet = false;
    int64_t ret = 0; // result of its blocking call (0 woken, 1 timeout), set when it continues

    explicit Thread(uint64_t id) : id(id) {}
  };

  typedef std::unique_ptr<Thread> ThreadP;

  Machine& m;
  std::vector<ThreadP> order; // live threads
  Thread* cur = nullptr;
  Thread* mainThread = nullptr; // null once it has ended
  Cpu::Context initial =
      nullptr; // the CPU state at the start: threads begin from it (registers cleared)
  std::map<uint64_t, std::vector<uint64_t>> free_stacks; // stack size -> stacks of ended threads
  double skew = 0; // virtual time: the clock jumps when all threads wait for a timeout
  uint64_t bseq = 0;
  bool switch_ = false;  // a system call asks for a thread switch
  bool rearm = false;    // a system call asks to start the run again (a thread was created)
  uint64_t cur_addr = 0; // emu_thread_current of the C library
  uint64_t libcLo = 0, libcHi = 0; // the part of the C library in which a thread is not preempted

  double now() const;
  void block(uint64_t key, uint64_t us);
  uint64_t wake(uint64_t key, int64_t n);
  Thread* pick();
  void clearMonitor();
  void startThread(Thread* th);
  void switchTo(Thread* nxt);
  uint64_t curPc();
};
