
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

void Scheduler::setup(const SymMap& tsyms, const Bytes& lib_img) {
  const ArchInfo& ai = m.arch();
  mainThread = new Thread(1);
  order.emplace_back(mainThread);
  cur = mainThread;

  auto it = tsyms.find("_emu_thread_current");
  if (it != tsyms.end()) {
    cur_addr = it->second;
    m.mem().writeWord(cur_addr, 1, ai.ws);
  }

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

std::string Scheduler::whereSuffix() const {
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
      free_stacks[cur->size].push_back(cur->stack);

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
    if (cur_addr) {
      m.mem().writeWord(cur_addr, nxt->id, m.arch().ws);
    }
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
    case guest::Call::ThreadCreate: { // emu_tnew(block): block = entry, fn, arg, stack size, number
                                      // of the thread
      uint64_t b[5];

      for (int i = 0; i < 5; i++) {
        b[i] = mem.readWord(r0 + i * ai.ws, ai.ws);
      }

      uint64_t size = roundup(std::max<uint64_t>(b[3], 4 * ai.page), ai.page), base;
      auto& fl = free_stacks[size];

      if (!fl.empty()) {
        base = fl.back();
        fl.pop_back();
      } else if (m.heapNext + size > HEAP_LIMIT) {
        m.setRet(35);
        return;
      } // EAGAIN
      else {
        base = m.heapNext;
        mem.mmapOrDie(base, size, MEM_R | MEM_W);
        m.heapNext += size + ai.page; // unmapped guard page below the next block
      }

      Thread* t = new Thread(b[4]);
      t->entry = b[0];
      t->fn = b[1];
      t->arg = b[2];
      t->stack = base;
      t->size = size;
      order.emplace_back(t);
      rearm = true;
      m.cpu().stop();
      m.setRet(0);
      break;
    }

    case guest::Call::ThreadBlock:
      block(r0, r1);
      break;                        // emu_tblock(key, microseconds or -1): 0 woken, 1 timeout

    case guest::Call::ThreadWake: { // emu_twake(key, n or -1): the number woken
      int64_t n = ai.ws == 4 ? (int64_t)(int32_t)r1 : (int64_t)r1;
      m.setRet(wake(r0, n));
      break;
    }

    case guest::Call::ThreadYield:
      switch_ = true;
      m.cpu().stop();
      break;                      // emu_tyield

    case guest::Call::ThreadExit: // emu_texit: the thread ends
      cur->state = DONE;
      switch_ = true;
      m.cpu().stop();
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
