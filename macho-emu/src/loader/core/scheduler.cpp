
// The thread scheduler: block/wake, virtual time, deadlock detection (122), clrex between threads
// and the preemption rule for __emulibc. See core/scheduler.h.
#include <algorithm>
#include <time.h>
#include "core/scheduler.h"
#include "core/machine.h"
#include "macho/macho.h"

Scheduler::~Scheduler() {
  // The CPU (a member of Machine declared before the scheduler) is still alive here.
  if (initial) {
    m.cpu().contextFree(initial);
  }

  for (auto& t : order) {
    if (t->ctx) {
      m.cpu().contextFree(t->ctx);
    }
  }
}

void Scheduler::setup(const Bytes& lib_img) {
  const ArchInfo& ai = m.arch();
  mainThread = new Thread(1);
  order.emplace_back(mainThread);
  cur = mainThread;

  if (!lib_img.empty()) {
    for (const SegInfo& seg : machoSegments(lib_img)) {
      for (const Section& s : seg.secs) {
        if (s.name == "__emulibc") {
          libcLo = s.addr;
          libcHi = s.addr + s.size;
        }
      }
    }
  }

  // The native runner needs no clrex page: it interrupts the program with a signal, and the
  // return from it clears the exclusive monitor.
  if (!ai.x86 && !m.args.native) {
    static const uint8_t clrex_a64[4] = {0x5f, 0x30, 0x03, 0xd5};
    static const uint8_t clrex_arm[4] = {0x1f, 0xf0, 0x7f, 0xf5};
    m.mem().mmapOrDie(CLREX_STUB, 0x4000, MEM_R | MEM_X);
    m.mem().mustWrite(CLREX_STUB, ai.a64 ? clrex_a64 : clrex_arm, 4);
  }

  initial = m.cpu().contextSave();
}

uint64_t Scheduler::currentId() const {
  uint64_t id = m.cpu().threadId();

  return id ? id : cur ? cur->id : 1;
}

std::string Scheduler::whereSuffix() const {
  uint64_t id = m.cpu().threadId();

  if (id > 1) {
    return fmt(" (thread %llu)", (unsigned long long)id);
  }

  if (cur && (order.size() > 1 || cur != mainThread)) {
    return fmt(" (thread %llu)", (unsigned long long)cur->id);
  }

  return "";
}

double Scheduler::now() const {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9 + skew;
}

uint64_t Scheduler::curPc() {
  return m.cpu().reg(R_PC); // ARM32: includes the Thumb bit
}

void Scheduler::block(uint64_t key, uint64_t us) {
  Thread* th = cur;
  uint64_t all = m.arch().ws == 4 ? 0xffffffffull : ~0ull;
  us &= all;
  th->state = BLOCKED;
  th->key = key;
  th->hasDeadline = us != all; // all ones: no timeout

  if (th->hasDeadline) {
    th->deadline = now() + us / 1e6;
  }

  th->seq = ++bseq;
  th->hasRet = true;
  th->ret = 0;
  switch_ = true;
  m.cpu().stop();
}

uint64_t Scheduler::wake(uint64_t key, int64_t n) {
  std::vector<Thread*> w;

  for (auto& t : order) {
    if (t->state == BLOCKED && t->key == key) {
      w.push_back(t.get());
    }
  }

  std::sort(w.begin(), w.end(), [](Thread* a, Thread* b) { return a->seq < b->seq; });
  if (n >= 0 && (uint64_t)n < w.size()) {
    w.resize(n);
  }

  for (Thread* t : w) {
    t->state = READY;
    t->hasRet = true;
    t->ret = 0;
  }

  return w.size();
}

// The next thread to run (round robin after the current one), or null when all have ended. When
// none can run but some wait for a timeout, the virtual clock jumps to the earliest; when none can
// run at all: deadlock.
Scheduler::Thread* Scheduler::pick() {
  for (;;) {
    double t = now();

    for (auto& th : order) {
      if (th->state == BLOCKED && th->hasDeadline && th->deadline <= t) {
        th->state = READY;
        th->hasRet = true;
        th->ret = 1;
      }
    }

    size_t n = order.size(), i = 0;

    for (; i < n; i++) {
      if (order[i].get() == cur) {
        break;
      }
    }

    for (size_t k = 1; k <= n; k++) {
      Thread* th = order[(i + k) % n].get();

      if (th->state == READY) {
        return th;
      }
    }

    size_t cnt = 0;
    bool dl = false;
    double earliest = 0;
    std::string w;

    for (auto& th : order) {
      if (th->state != BLOCKED) {
        continue;
      }

      w += (cnt++ ? ", " : "") + fmt("thread %llu waits at 0x%llx", (unsigned long long)th->id,
                                     (unsigned long long)th->key);
      if (th->hasDeadline && (!dl || th->deadline < earliest)) {
        dl = true;
        earliest = th->deadline;
      }
    }

    if (!cnt) {
      return nullptr;
    }

    if (!dl) {
      throw Fail(EXIT_DEADLOCK, fmt("deadlock: all %zu threads are blocked (", cnt) + w + ")");
    }

    skew += earliest - t;
  }
}

// Clear the exclusive monitor (ldrex/strex, ldxr/stxr): the state that is saved with a thread holds
// it, and a store-exclusive after a switch must fail. Run a clrex from a page of its own.
void Scheduler::clearMonitor() {
  const ArchInfo& ai = m.arch();

  if (ai.x86 || m.args.native) {
    return; // x86: no exclusive monitor; native: the return from the signal clears it
  }

  Cpu& c = m.cpu();
  Fault f;
  uint64_t pc = c.reg(R_PC);

  if (ai.a64) {
    c.setReg(R_PC, CLREX_STUB);
    c.run(CLREX_STUB, CLREX_STUB + 4, 0, 1, f);
    c.setReg(R_PC, pc);
  } else {
    uint64_t cpsr = c.reg(R_CPSR);
    c.setReg(R_CPSR, cpsr & ~0x0600fc20ull); // ARM state, no IT block
    c.run(CLREX_STUB, CLREX_STUB + 4, 0, 1, f);
    c.setReg(R_PC, pc); // R_PC carries the Thumb bit; this also clears the IT state of the CPSR
    c.setReg(R_CPSR,
             cpsr); // so restore the CPSR (IT state of a thread stopped inside an IT block) last
  }
}

// Set the registers of a thread that has not run yet: the initial state, so all other registers are
// cleared.
void Scheduler::startThread(Thread* th) {
  Cpu& c = m.cpu();
  const ArchInfo& ai = m.arch();
  c.contextRestore(initial);
  uint64_t top = (th->stack + th->size) & ~15ull;
  c.setReg(R_A0, th->fn);
  c.setReg(R_A1, th->arg);

  if (ai.x86) {
    m.mem().writeWord(top - 8, 0, 8); // as after a call: the (zero) return address is at [rsp]
    c.setReg(R_SP, top - 8);
    c.setReg(R_PC, th->entry);
    return;
  }

  c.setReg(R_SP, top);
  if (!ai.a64) {
    c.setReg(R_LR, 0);
  }

  c.setReg(R_PC, th->entry); // ARM32: bit 0 of the entry (Thumb) goes to the CPSR through setReg
}

void Scheduler::switchTo(Thread* nxt) {
  Cpu& c = m.cpu();

  if (nxt != cur) {
    if (cur->state != DONE) {
      clearMonitor();
      cur->ctx = c.contextSave();
    } else {
      if (cur == mainThread) {
        mainThread = nullptr;
      }

      for (size_t i = 0; i < order.size(); i++) {
        if (order[i].get() == cur) {
          order.erase(order.begin() + i);
          break;
        }
      }
    }

    if (!nxt->ctx) {
      startThread(nxt);
    } else {
      c.contextRestore(nxt->ctx);
      c.contextFree(nxt->ctx);
      nxt->ctx = nullptr;
    }

    cur = nxt;
  }

  if (nxt->hasRet) {
    m.setRet(nxt->ret);
    nxt->hasRet = false;
  }
}

void Scheduler::syscall(uint64_t num, uint64_t r0, uint64_t r1) {
  Memory& mem = m.mem();
  const ArchInfo& ai = m.arch();

  switch (num) {
    case guest::Call::ThreadCreate: { // emu_tnew(block): block = entry, fn, arg, stack base, stack
                                      // size, number of the thread
      uint64_t b[6];

      for (int i = 0; i < 6; i++) {
        b[i] = mem.readWord(r0 + i * ai.ws, ai.ws);
      }

      if (m.cpu().realThreads()) { // the thread runs on a thread of the host
        uint64_t top = (b[3] + b[4]) & ~15ull;
        uint64_t sp = top;

        if (ai.x86) {
          m.mem().writeWord(top - 8, 0, 8); // as after a call: the (zero) return address is at [rsp]
          sp = top - 8;
        }

        m.setRet(m.cpu().spawnThread(b[0], sp, b[1], b[2], b[5]));
        break;
      }

      Thread* t = new Thread(b[5]);
      t->entry = b[0];
      t->fn = b[1];
      t->arg = b[2];
      t->stack = b[3];
      t->size = b[4];
      order.emplace_back(t);
      rearm = true;
      m.cpu().stop();
      m.setRet(0);
      break;
    }

    case guest::Call::FutexWait: {   // emu_fwait(address, value, microseconds or -1): 0 woken, 1
                                     // timeout, 2 the word was not equal to the value
      if ((uint32_t)mem.readWord(r0, 4) != (uint32_t)r1) {
        m.setRet(2);
        break;
      }

      block(r0, m.reg(R_A2));
      break;
    }

    case guest::Call::FutexWake: {   // emu_fwake(address, n or -1): the number woken
      int64_t n = ai.ws == 4 ? (int64_t)(int32_t)r1 : (int64_t)r1;
      m.setRet(wake(r0, n));
      break;
    }

    case guest::Call::ThreadYield:
      if (m.cpu().realThreads()) {
        break; // the helper yields itself; not reached
      }

      switch_ = true;
      m.cpu().stop();
      break;                      // emu_tyield

    case guest::Call::ThreadExit: // emu_texit(tid): the thread ends; the word TID becomes 0 and its
                                  // waiters wake (like CLONE_CHILD_CLEARTID)
      cur->state = DONE;
      switch_ = true;
      m.cpu().stop();

      if (r0) {
        mem.writeWord(r0, 0, 4);
        wake(r0, -1);
      }

      break;

    default:
      throw Fail(EXIT_BAD_SYSCALL,
                 fmt("unknown system call %llu at %s", (unsigned long long)num, m.where().c_str()));
  }
}

bool Scheduler::afterRun(uint64_t pc, uint64_t& start, bool& extend) {
  (void)pc;
  start = curPc();

  if (switch_ || (multi() && !rearm)) {
    // Preempted inside the C library: go on a bit, switch later.
    if (!switch_ && libcLo && libcLo <= (start & ~1ull) && (start & ~1ull) < libcHi) {
      extend = true;
      return true;
    }

    Thread* nxt = pick();
    if (!nxt) {
      m.exitStatus = 0;
      return false;
    } // every thread has ended

    switchTo(nxt);
    start = curPc();
    return true;
  }

  return rearm; // a thread was created: run again; otherwise the limit of a single thread
}
