// The native runner: the program runs on the CPU of the host in a helper process
// (native-runner/helper.c). This process keeps the memory of the program (one memfd per mapping,
// mapped here and, through SCM_RIGHTS, into the helper) and answers the system calls that the
// helper traps with seccomp. The registers are the slots of the register block of the system call
// that is running.
#ifndef __APPLE__
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <map>
#include <memory>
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

NativeCpu::NativeCpu(ArchKind arch, CpuHandler* h) : handler(h), x86(arch == ARCH_X86_64) {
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

  regs.assign(slots->nregs, 0);
  wmask = slots->wsize == 8 ? ~0ull : 0xffffffffull;

  try {
    launch();
  } catch (Fail&) {
    pid = -1;
  } // the helper starts now, while the loader parses and maps; run() reports a failure
}

NativeCpu::~NativeCpu() {
  killHelper();

  if (sock >= 0) {
    close(sock);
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
  return slot >= 0 ? regs[slot] : 0;
}

uint64_t NativeCpu::reg(Reg r) {
  int s = slotOf(r);
  return s < 0 ? 0 : regs[s];
}

void NativeCpu::setReg(Reg r, uint64_t v) {
  int s = slotOf(r);

  if (s >= 0) {
    regs[s] = v & wmask;
  }
}

void NativeCpu::stop() {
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

  regs[slots->pc] = start & wmask;

  try {
    sendBlock();

    for (;;) {
      uint64_t kind;

      if (!recvBlock(deadline, kind)) {
        killHelper();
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

      sendBlock();
    }
  } catch (...) {
    killHelper();
    throw;
  }
}

Cpu::Context NativeCpu::contextSave() {
  Ctx* c = new Ctx{regs, 0};

  if (!started) {
    return c; // the start state: slot 0 of the helper, which it takes before the program starts
  }

  size_t s = 1;

  while (s < slotUsed.size() && slotUsed[s]) {
    s++;
  }

  if (s >= 80) { // NSLOTS in native-runner/helper.c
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
  regs = c->regs;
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

    if (syscall(SYS_close_range, 4, ~0u, 0) != 0) { // old kernel: close what can be open
      for (int fd = 4; fd < 1024; fd++) {
        close(fd);
      }
    }

    char* av[] = {const_cast<char*>(path.c_str()), nullptr};
    execv(path.c_str(), av);
    _exit(127);
  }

  close(sv[1]);
  sock = sv[0];
}

void NativeCpu::sendBlock() {
  std::vector<Op> pending;
  pending.swap(ops);
  size_t total = 0, i = 0;
  const size_t CHUNK = 128;
  const size_t rb = (size_t)slots->nregs * slots->wsize;
  do {
    size_t k = std::min(CHUNK, pending.size() - i);
    bool last = i + k >= pending.size();
    std::vector<uint8_t> msg(16 + rb + k * 32);
    uint64_t hdr[2] = {k, last ? 1u : 0u};
    memcpy(msg.data(), hdr, 16);

    for (int s = 0; s < slots->nregs; s++) {
      if (slots->wsize == 8) {
        memcpy(&msg[16 + s * 8], &regs[s], 8);
      } else {
        uint32_t v = (uint32_t)regs[s];
        memcpy(&msg[16 + s * 4], &v, 4);
      }
    }

    std::vector<int> fds;

    for (size_t j = 0; j < k; j++) {
      const Op& o = pending[i + j];
      uint64_t w[4] = {o.kind, o.addr, o.size, o.prot};
      memcpy(&msg[16 + rb + j * 32], w, 32);

      if (o.kind == MappingOp::MapShared || o.kind == MappingOp::MapPrivate) {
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

    ssize_t r = sendmsg(sock, &mh, MSG_NOSIGNAL);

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
    total += k;
  } while (i < pending.size());
  (void)total;
}

bool NativeCpu::recvBlock(double deadline, uint64_t& kind) {
  const size_t rb = (size_t)slots->nregs * slots->wsize;
  std::vector<uint8_t> buf(rb + 8);

  for (;;) {
    int ms = -1;

    if (deadline) {
      double left = deadline - nowS();

      if (left <= 0) {
        return false;
      }

      ms = (int)(left * 1000) + 1;
    }

    pollfd p = {sock, POLLIN, 0};
    int pr = poll(&p, 1, ms);

    if (pr < 0 && errno == EINTR) {
      continue;
    }

    if (pr == 0) {
      continue; // re-check the deadline
    }

    ssize_t n = pr < 0 ? -1 : ::recv(sock, buf.data(), buf.size(), 0);
    if (n < 0 && errno == EINTR) {
      continue;
    }

    if (n != (ssize_t)rb + 8) {
      helperEnded();
    }

    memcpy(&kind, &buf[rb], 8);

    for (int s = 0; s < slots->nregs; s++) {
      if (slots->wsize == 8) {
        memcpy(&regs[s], &buf[s * 8], 8);
      } else {
        uint32_t v;
        memcpy(&v, &buf[s * 4], 4);
        regs[s] = v;
      }
    }

    return true;
  }
}

[[noreturn]] void NativeCpu::helperEnded() {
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

    throw Fail(code, std::string("program terminated by ") + sigName(sig));
  }

  int ex = WIFEXITED(st) ? WEXITSTATUS(st) : -1;

  // The helper reports setup failures before it can return a register block.
  enum HelperStatus { NoNewPrivilegesFailed = 122, InstallFilterFailed = 123 };

  if (ex == NoNewPrivilegesFailed || ex == InstallFilterFailed) {
    throw Fail(
        EXIT_INTERNAL,
        "the helper cannot install its seccomp filter (the kernel needs CONFIG_SECCOMP_FILTER)");
  }

  throw Fail(EXIT_INTERNAL, fmt("the helper ended with status %d", ex));
}

void NativeCpu::killHelper() {
  if (pid > 0) {
    kill(pid, SIGKILL);
    int st = 0;

    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
    }

    status = st;
    pid = -2; // ended: a later run() would need a new helper
  }
}
} // namespace

std::unique_ptr<Cpu> makeNativeCpu(ArchKind arch, const std::string& program, CpuHandler* h) {
  utsname u;
  uname(&u);
  std::string host = u.machine;
  bool x86 = arch == ARCH_X86_64;

  if (host != (x86 ? "x86_64" : "aarch64")) {
    throw Fail(EXIT_BAD_IMAGE, program + ": --native runs " + (x86 ? "x86_64" : "ARM") +
                                   " programs on " + (x86 ? "x86_64" : "aarch64") +
                                   " hosts only, this one is " + host);
  }

  return std::unique_ptr<Cpu>(new native::NativeCpu(arch, h));
}

#else // macOS: the native mode needs seccomp, memfd and Linux system calls; driver/options.cpp
      // rejects --native.

#include "cpu/cpu.h"
#include "support/bytes.h"

std::unique_ptr<Cpu> makeNativeCpu(ArchKind, const std::string&, CpuHandler*) {
  throw Fail(EXIT_BAD_IMAGE, "--native is not supported on macOS");
}

#endif
