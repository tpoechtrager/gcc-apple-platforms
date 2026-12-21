// The native runner: the program runs on the CPU of the host in a helper process
// (native-runner/helper.c). This process keeps the memory of the program (one memfd per mapping,
// mapped here and, through SCM_RIGHTS, into the helper) and answers the system calls that the
// helper traps with seccomp. The registers are the slots of the register block of the system call
// that is running.
#ifndef __APPLE__
#include <errno.h>
#include <sched.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <chrono>
#include <map>
#include <memory>
#include <thread>
#include "cpu/cpu.h"
#include "macho/macho.h"

#include "native.h"

namespace native {
const Area AREA32 = {0xe0000000ull, 1ull << 32};
const Area AREA64 = {0x4000000000ull, 0x4001000000ull};
const Slots SLOTS_A32 = {16, 4, 15, 14, 13, 7, 12, {0, 1, 2, 3, 4, 5}, 0};
const Slots SLOTS_A64 = {33, 8, 32, 30, 31, 29, 16, {0, 1, 2, 3, 4, 5}, 0};

// x86_64: rax, rdi, rsi, rdx, r10, r8, r9, rsp, rcx, r11, rip, -, rbp; the role LR is the stack
// pointer.
const Slots SLOTS_X86 = {16, 8, 10, 7, 7, 12, 0, {1, 2, 3, 4, 5, 6}, 0};

static double nowS() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static const char* sigName(int sig) {
  switch (sig) {
    case SIGILL:
      return "SIGILL";
    case SIGSEGV:
      return "SIGSEGV";
    case SIGBUS:
      return "SIGBUS";
    case SIGFPE:
      return "SIGFPE";
    case SIGTRAP:
      return "SIGTRAP";
    case SIGABRT:
      return "SIGABRT";
    case SIGKILL:
      return "SIGKILL";
    case SIGTERM:
      return "SIGTERM";
    case SIGSYS:
      return "SIGSYS";
    default:
      return "a signal";
  }
}

thread_local NativeCpu::Chan* NativeCpu::tc = nullptr;
thread_local std::unique_lock<std::mutex>* NativeCpu::tlk = nullptr;

NativeCpu::NativeCpu(ArchKind arch, const std::vector<std::string>& argv, CpuHandler* h, bool realThreads)
    : handler(h), x86(arch == ARCH_X86_64), real(realThreads), guestArgv(argv) {
#ifdef __linux__
  if (!real) {
    affinity.reset(new RunnerAffinity);
  }
#endif

  if (arch == ARCH_X86_64) {
    slots = &SLOTS_X86;
    helper = "helper-x86_64";
    area = AREA64;
  } else if (arch == ARCH_ARM32) {
    slots = &SLOTS_A32;
    helper = "helper32";
    area = AREA32;
  } else {
    slots = &SLOTS_A64;
    helper = "helper64";
    area = AREA64;
  }

  mainChan.regs.assign(slots->nregs, 0);
  wmask = slots->wsize == 8 ? ~0ull : 0xffffffffull;

  try {
    launch();
  } catch (Fail&) {
    pid = -1;
  } // the helper starts now, while the loader parses and maps; run() reports a failure
}

NativeCpu::~NativeCpu() {
  killHelper();

  if (mainChan.sock >= 0) {
    close(mainChan.sock);
  }

  for (auto& e : ops) {
    if (e.owned) {
      close(e.fd);
    }
  }

  for (auto& kv : regions) {
    release(kv.second);
  }
}

uint64_t NativeCpu::regVal(int slot) const {
  return slot >= 0 ? (tc ? tc->regs[slot] : mainChan.regs[slot]) : 0;
}

uint64_t NativeCpu::reg(Reg r) {
  int s = slotOf(r);
  return s < 0 ? 0 : C().regs[s];
}

void NativeCpu::setReg(Reg r, uint64_t v) {
  int s = slotOf(r);

  if (s >= 0) {
    C().regs[s] = v & wmask;
  }
}

void NativeCpu::stop() {
  if (real) { // exit or abort of a thread: the program ends, all its threads with it
    ended = exited = true;
    killHelper(false);
    endCv.notify_all();
    return;
  }

  stopped = true;
}

bool NativeCpu::run(uint64_t start, uint64_t, uint64_t timeout_us, uint64_t count, Fault&) {
  // Instruction counts do not exist natively; the time limit does.
  double deadline = timeout_us ? nowS() + timeout_us * 1e-6 : 0;
  stopped = false;
  started = true;

  if (pid == -1) {
    launch();
  }

  if (count != sliceUs) {
    sliceUs = count;
    ops.push_back({SetSlice, count, 0, 0, -1, false});
  }

  mainChan.regs[slots->pc] = start & wmask;
  pushName();

  try {
    sendBlock(mainChan);

    for (;;) {
      uint64_t kind;

      RecvResult rr = recvBlock(mainChan, deadline, kind);

      if (rr == Eof) {
        helperEnded();
      }

      if (rr == TimedOut) {
        killHelper(false);
        return true;
      } // time limit: the caller reports it

      if (kind == TrapSliceEnd) {
        return true; // the scheduler decides which thread goes on
      }

      if (x86) {
        handler->syscallInsn(); // the trapped `syscall` instruction
      } else {
        handler->interrupt(2); // svc
      }

      if (stopped) {
        return true; // the helper waits for the next block; the destructor ends it
      }

      sendBlock(mainChan);
    }
  } catch (...) {
    killHelper(false);
    throw;
  }
}

Cpu::Context NativeCpu::contextSave() {
  Ctx* c = new Ctx{mainChan.regs, 0};

  if (!started) {
    return c; // the start state: slot 0 of the helper, which it takes before the program starts
  }

  size_t s = 1;

  while (s < slotUsed.size() && slotUsed[s]) {
    s++;
  }

  if (s >= 4112) { // NSLOTS in native-runner/helper.c
    delete c;
    throw Fail(EXIT_INTERNAL, "too many thread contexts");
  }

  if (s >= slotUsed.size()) {
    slotUsed.resize(s + 1);
  }

  slotUsed[s] = true;
  c->slot = (int)s;
  ops.push_back({CtxSave, s, 0, 0, -1, false});
  return c;
}

void NativeCpu::contextRestore(Context ctx) {
  Ctx* c = static_cast<Ctx*>(ctx);
  mainChan.regs = c->regs;
  ops.push_back({CtxRestore, (uint64_t)c->slot, 0, 0, -1, false});
}

void NativeCpu::contextFree(Context ctx) {
  Ctx* c = static_cast<Ctx*>(ctx);

  if (c->slot > 0) {
    slotUsed[c->slot] = false;
  }

  delete c;
}

int NativeCpu::slotOf(Reg r) const {
  switch (r) {
    case R_PC:
      return slots->pc;
    case R_LR:
      return slots->lr;
    case R_SP:
      return slots->sp;
    case R_FP:
      return slots->fp;
    case R_NUM:
      return slots->num;
    case R_A0:
    case R_A1:
    case R_A2:
    case R_A3:
    case R_A4:
    case R_A5:
      return slots->a[r - R_A0];
    case R_RET:
      return slots->ret;
    default:
      return -1; // CPSR: no slot
  }
}

// The helper names its process (and, by inheritance, its threads) after the program: htop and ps show it in the
// column of the command. The name has 15 characters at most.
void NativeCpu::pushName() {
  const std::string& p = guestArgv[0];
  std::string name = p.substr(p.rfind('/') == std::string::npos ? 0 : p.rfind('/') + 1).substr(0, 15);
  uint64_t w[3] = {};

  memcpy(w, name.data(), name.size());
  ops.push_back({SetName, w[0], w[1], w[2], -1, false});
}

void NativeCpu::launch() {
  std::string self(4096, 0);
  ssize_t n = readlink("/proc/self/exe", &self[0], self.size() - 1);

  if (n <= 0) {
    throw Fail(EXIT_INTERNAL, "cannot find the path of the loader");
  }

  self.resize(n);
  std::string path = g_emu_dir + "/build/native-runner/" + helper;

  if (access(path.c_str(), X_OK) != 0) {
    throw Fail(EXIT_BAD_IMAGE, "cannot run " + path + " (build it with make helpers)");
  }

  int sv[2];
  if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, sv) != 0) {
    throw Fail(EXIT_INTERNAL, "socketpair failed");
  }

  fflush(stdout);
  fflush(stderr);
  pid = fork();

  if (pid < 0) {
    close(sv[0]);
    close(sv[1]);
    throw Fail(EXIT_INTERNAL, "fork failed");
  }

  if (pid == 0) {
    if (sv[1] != 3) {
      dup2(sv[1], 3);
    } else {
      fcntl(3, F_SETFD, 0);
    }

    // The helper does not use them. As a holder of the output pipes it would delay the end of file for the reader
    // until its own exit.
    int nul = open("/dev/null", O_RDWR);

    if (nul > 2) {
      dup2(nul, 0);
      dup2(nul, 1);
      dup2(nul, 2);
    }

    if (syscall(SYS_close_range, 4, ~0u, 0) != 0) { // old kernel: close what can be open
      for (int fd = 4; fd < 1024; fd++) {
        close(fd);
      }
    }

    // ps and htop show the program and its arguments, not the path of the helper (which ignores its argv).
    std::vector<char*> gav;

    for (auto& a : guestArgv) {
      gav.push_back(const_cast<char*>(a.c_str()));
    }

    gav.push_back(nullptr);
    execv(path.c_str(), gav.data());

    if (errno == E2BIG) { // too many or too long arguments: the helper does not need them
      char* av[] = {const_cast<char*>(path.c_str()), nullptr};
      execv(path.c_str(), av);
    }

    _exit(127);
  }

  close(sv[1]);
  mainChan.sock = sv[0];
}

void NativeCpu::sendBlock(Chan& ch) {
  std::vector<Op> pending;
  pending.swap(ops);
  size_t i = 0;
  const size_t CHUNK = 128;
  const size_t rb = (size_t)slots->nregs * slots->wsize;
  do {
    size_t k = std::min(CHUNK, pending.size() - i);
    bool last = i + k >= pending.size();
    std::vector<uint8_t> msg(24 + rb + k * 32);
    // With real threads the helper applies the operations of different messages in the order of the numbers.
    uint64_t hdr[3] = {k, last ? 1u : 0u, real && k ? ++opSeq : 0};
    memcpy(msg.data(), hdr, 24);

    for (int s = 0; s < slots->nregs; s++) {
      if (slots->wsize == 8) {
        memcpy(&msg[24 + s * 8], &ch.regs[s], 8);
      } else {
        uint32_t v = (uint32_t)ch.regs[s];
        memcpy(&msg[24 + s * 4], &v, 4);
      }
    }

    std::vector<int> fds;

    for (size_t j = 0; j < k; j++) {
      const Op& o = pending[i + j];
      uint64_t w[4] = {o.kind, o.addr, o.size, o.prot};
      memcpy(&msg[24 + rb + j * 32], w, 32);

      if (o.kind == MappingOp::MapShared || o.kind == MappingOp::MapPrivate ||
          o.kind == MappingOp::Spawn) {
        fds.push_back(o.fd);
      }
    }

    iovec iov = {msg.data(), msg.size()};
    msghdr mh;
    memset(&mh, 0, sizeof mh);
    mh.msg_iov = &iov;
    mh.msg_iovlen = 1;
    std::vector<char> ctl;

    if (!fds.empty()) {
      ctl.assign(CMSG_SPACE(fds.size() * sizeof(int)), 0);
      mh.msg_control = ctl.data();
      mh.msg_controllen = ctl.size();
      cmsghdr* c = CMSG_FIRSTHDR(&mh);
      c->cmsg_level = SOL_SOCKET;
      c->cmsg_type = SCM_RIGHTS;
      c->cmsg_len = CMSG_LEN(fds.size() * sizeof(int));
      memcpy(CMSG_DATA(c), fds.data(), fds.size() * sizeof(int));
    }

    ssize_t r = sendmsg(ch.sock, &mh, MSG_NOSIGNAL);

    for (size_t j = 0; j < k; j++) {
      if (pending[i + j].owned) {
        close(pending[i + j].fd);
      }
    }

    if (r < 0) { // the helper died: the next receive reports how
      for (size_t j = k; i + j < pending.size(); j++) {
        if (pending[i + j].owned) {
          close(pending[i + j].fd);
        }
      }

      return;
    }

    i += k;
  } while (i < pending.size());
}

// Polls of a channel before the loader sleeps in poll(). On an x86_64 PC a wake-up costs about 57 us and the
// polls save it. On the aarch64 phone (Dimensity 9000) they only cost: compiling hello.cpp took 1.33 s without and
// 1.53 s with 200 polls, so only x86_64 polls. None with one CPU either, where the helper cannot run during them.
static int spinTries() {
  static const int tries = [] {
#if defined(__x86_64__)
    cpu_set_t set;

    return sched_getaffinity(0, sizeof set, &set) == 0 && CPU_COUNT(&set) > 1 ? 200 : 0;
#else
    return 0;
#endif
  }();
  return tries;
}

NativeCpu::RecvResult NativeCpu::recvBlock(Chan& ch, double deadline, uint64_t& kind) {
  const size_t rb = (size_t)slots->nregs * slots->wsize;
  std::vector<uint8_t> buf(rb + 8);

  for (;;) {
    int ms = -1;

    if (deadline) {
      double left = deadline - nowS();

      if (left <= 0) {
        return TimedOut;
      }

      ms = (int)(left * 1000) + 1;
    }

    // The program usually sends its next system call within a few microseconds. Waking a sleeping process
    // takes several times that.
    ssize_t n = -1;
    bool again = true;

    for (int i = 0; i < spinTries() && again; i++) {
      n = ::recv(ch.sock, buf.data(), buf.size(), MSG_DONTWAIT);
      // 0 is the end of the channel, unless the helper has sent its last message and closed the socket while this
      // call looked at the queue (the kernel reports the close but not the message). poll() and a recv without
      // MSG_DONTWAIT below see both.
      again = (n < 0 && errno == EAGAIN) || n == 0;
    }

    if (again) {
      pollfd p = {ch.sock, POLLIN, 0};
      int pr = poll(&p, 1, ms);

      if (pr < 0 && errno == EINTR) {
        continue;
      }

      if (pr == 0) {
        continue; // re-check the deadline
      }

      n = pr < 0 ? -1 : ::recv(ch.sock, buf.data(), buf.size(), 0);
    }

    if (n < 0 && errno == EINTR) {
      continue;
    }

    if (n != (ssize_t)rb + 8) {
      return Eof;
    }

    memcpy(&kind, &buf[rb], 8);

    for (int s = 0; s < slots->nregs; s++) {
      if (slots->wsize == 8) {
        memcpy(&ch.regs[s], &buf[s * 8], 8);
      } else {
        uint32_t v;
        memcpy(&v, &buf[s * 4], 4);
        ch.regs[s] = v;
      }
    }

    return Received;
  }
}

Fail NativeCpu::helperFailure() {
  killHelper();
  int st = status;

  if (WIFSIGNALED(st)) {
    int sig = WTERMSIG(st);
    int code = EXIT_INTERNAL;

    switch (sig) {
      case SIGILL:
        code = EXIT_UNDEFINED;
        break;

      case SIGBUS:
      case SIGSEGV:
        code = EXIT_READ_FAULT;
        break;

      case SIGFPE:
      case SIGTRAP:
        code = EXIT_OTHER_EXCEPTION;
        break;
    }

    return Fail(code, std::string("program terminated by ") + sigName(sig));
  }

  int ex = WIFEXITED(st) ? WEXITSTATUS(st) : -1;

  // The helper reports setup failures before it can return a register block.
  enum HelperStatus { NoNewPrivilegesFailed = 122, InstallFilterFailed = 123 };

  if (ex == NoNewPrivilegesFailed || ex == InstallFilterFailed) {
    return Fail(
        EXIT_INTERNAL,
        "the helper cannot install its seccomp filter (the kernel needs CONFIG_SECCOMP_FILTER)");
  }

  return Fail(EXIT_INTERNAL, fmt("the helper ended with status %d", ex));
}

[[noreturn]] void NativeCpu::helperEnded() {
  throw helperFailure();
}

void NativeCpu::killHelper(bool wait) {
  if (pid > 0) {
    kill(pid, SIGKILL);
    int st = 0;

    if (!wait) {
      pid = -2;
      return;
    }

    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
    }

    status = st;
    pid = -2; // ended: a later run() would need a new helper
  }
}

void NativeCpu::shutdown() {
  if (!real) {
    killHelper();
    return;
  }

  // From the exec call, the thread holds the lock already; from main() after an error it does not.
  std::unique_lock<std::mutex> l(lock, std::defer_lock);

  if (!tlk || !tlk->owns_lock()) {
    l.lock();
  }

  ended = true;
  killHelper();
  endCv.notify_all();
}

// ---- Real threads ----

uint64_t NativeCpu::threadId() const {
  return real && tc ? tc->id : 0;
}

void NativeCpu::hostWait(bool begin) {
  if (!real || !tlk) {
    return;
  }

  if (begin) {
    tlk->unlock();
  } else {
    tlk->lock();
  }
}

// The program ends: E is the reason (null: it called exit or all its threads ended). The caller holds the lock.
void NativeCpu::endProgram(std::exception_ptr e) {
  if (!ended) {
    ended = true;

    if (e) {
      error = e;
    }

    killHelper(false);
  }

  endCv.notify_all();
}

void NativeCpu::serve(Chan& ch, double deadline, std::unique_lock<std::mutex>& l) {
  struct Reset { // L is gone when the function returns
    ~Reset() {
      tlk = nullptr;
    }
  } reset;

  tc = &ch;
  tlk = &l;

  for (;;) {
    uint64_t kind = 0;

    l.unlock();
    RecvResult rr = recvBlock(ch, deadline, kind);
    l.lock();

    if (ended) {
      return;
    }

    if (rr == TimedOut) {
      timedOut = true;
      endProgram(nullptr);
      return;
    }

    if (rr == Eof) {
      if (!ch.started) { // the helper could not start the thread
        live--;
        endCv.notify_all();
        return;
      }

      endProgram(std::make_exception_ptr(helperFailure()));
      return;
    }

    ch.started = true;

    if (kind == TrapThreadExit) {
      live--;
      close(ch.sock);
      ch.sock = -1;
      endCv.notify_all();
      return;
    }

    try {
      if (x86) {
        handler->syscallInsn();
      } else {
        handler->interrupt(2);
      }
    } catch (...) {
      endProgram(std::current_exception());
      return;
    }

    if (ended) {
      return;
    }

    sendBlock(ch);
  }
}

int NativeCpu::runThreads(uint64_t start, uint64_t timeout_us) {
  double deadline = timeout_us ? nowS() + timeout_us * 1e-6 : 0;
  std::unique_lock<std::mutex> l(lock);
  started = true;
  mainChan.started = true; // an end of the channel is the end of the helper

  // Every thread has a socket pair: 4096 threads need more than the usual soft limit of 1024 descriptors.
  rlimit nofile;

  if (getrlimit(RLIMIT_NOFILE, &nofile) == 0 && nofile.rlim_cur < nofile.rlim_max && nofile.rlim_cur < 16384) {
    nofile.rlim_cur = nofile.rlim_max < 16384 ? nofile.rlim_max : 16384;
    setrlimit(RLIMIT_NOFILE, &nofile);
  }

  if (pid == -1) {
    launch();
  }

  mainChan.regs[slots->pc] = start & wmask;
  pushName();
  ops.push_back({RealThreads, (uint64_t)slots->wsize, 0, 0, -1, false});
  sendBlock(mainChan);
  serve(mainChan, deadline, l);

  // The first thread has ended (or the program): wait for the others.
  while (!ended && live > 0) {
    if (deadline) {
      double left = deadline - nowS();

      if (left <= 0) {
        timedOut = true;
        endProgram(nullptr);
        break;
      }

      endCv.wait_for(l, std::chrono::duration<double>(left));
    } else {
      endCv.wait(l);
    }
  }

  if (error) {
    std::rethrow_exception(error);
  }

  if (timedOut) {
    return TimeLimit;
  }

  return exited ? ProgramExit : AllThreadsEnded;
}

int NativeCpu::spawnThread(uint64_t pc, uint64_t sp, uint64_t a0, uint64_t a1, uint64_t id) {
  int sv[2];

  if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, sv) != 0) {
    return 35; // EAGAIN
  }

  std::unique_ptr<Chan> ch(new Chan);
  ch->sock = sv[0];
  ch->id = id;
  ch->regs.assign(slots->nregs, 0);
  Chan* raw = ch.get();
  ops.push_back({Spawn, pc, sp, 0, sv[1], true});
  ops.push_back({SpawnArgs, a0, a1, 0, -1, false});
  workers.push_back(std::move(ch));
  live++;

  // The thread of the loader serves the channel; it ends with the thread or the program.
  std::thread([this, raw] {
    std::unique_lock<std::mutex> l(lock); // serve starts with the lock held
    serve(*raw, 0, l);
  }).detach();
  return 0;
}
} // namespace

std::unique_ptr<Cpu> makeNativeCpu(ArchKind arch, const std::vector<std::string>& argv, CpuHandler* h,
                                   bool real) {
  const std::string& program = argv[0];
  utsname u;
  uname(&u);
  std::string host = u.machine;
  bool x86 = arch == ARCH_X86_64;

  if (host != (x86 ? "x86_64" : "aarch64")) {
    throw Fail(EXIT_BAD_IMAGE, program + ": --native runs " + (x86 ? "x86_64" : "ARM") +
                                   " programs on " + (x86 ? "x86_64" : "aarch64") +
                                   " hosts only, this one is " + host);
  }

  return std::unique_ptr<Cpu>(new native::NativeCpu(arch, argv, h, real));
}

#else // macOS: the native mode needs seccomp, memfd and Linux system calls; driver/options.cpp
      // rejects --native.

#include "cpu/cpu.h"
#include "support/bytes.h"

std::unique_ptr<Cpu> makeNativeCpu(ArchKind, const std::vector<std::string>&, CpuHandler*, bool) {
  throw Fail(EXIT_BAD_IMAGE, "--native is not supported on macOS");
}

#endif
