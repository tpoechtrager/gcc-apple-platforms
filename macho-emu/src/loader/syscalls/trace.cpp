// The system call log of --trace: one line per call, like strace.
//   [thread] Name(arguments) = result
// The line of a call that does not return (Exit, Abort, Execv, Execve, FutexWait, ThreadYield,
// ThreadExit, an unknown number) is written before the call runs.
#include "core/machine.h"
#include "host.h"
#include <cstdio>
#include <cstring>

namespace {

// How a call reports an error. Check the call in the dispatcher before adding a row.
enum class Result {
  Plain,    // the value is the result
  Minus1,   // -1 on error, no errno
  NegErrno, // -errno on error
  PosErrno, // 0 or a Darwin errno
  Kern,     // 0 or a Mach kern_return_t
  Address,  // an address, or -1
};

struct CallInfo {
  uint64_t num;
  const char* name;
  Result result;
  bool returns; // false: the line is written before the call
};

const CallInfo CALLS[] = {
    {guest::Call::Exit, "Exit", Result::Plain, false},
    {guest::Call::Read, "Read", Result::Minus1, true},
    {guest::Call::Write, "Write", Result::Minus1, true},
    {guest::Call::Open, "Open", Result::Minus1, true},
    {guest::Call::Close, "Close", Result::Minus1, true},
    {guest::Call::Unlink, "Unlink", Result::Minus1, true},
    {guest::Call::GetPid, "GetPid", Result::Plain, true},
    {guest::Call::GetPpid, "GetPpid", Result::Plain, true},
    {guest::Call::Mmap, "Mmap", Result::Address, true},
    {guest::Call::Munmap, "Munmap", Result::Minus1, true},
    {guest::Call::Madvise, "Madvise", Result::Minus1, true},
    {guest::Call::MmapLow, "MmapLow", Result::Address, true},
    {guest::Call::Seek, "Seek", Result::Minus1, true},
    {guest::Call::Abort, "Abort", Result::Plain, false},
    {guest::Call::VmAllocate, "VmAllocate", Result::Kern, true},
    {guest::Call::VmDeallocate, "VmDeallocate", Result::Kern, true},
    {guest::Call::VmRemap, "VmRemap", Result::Kern, true},
    {guest::Call::FileInfo, "FileInfo", Result::PosErrno, true},
    {guest::Call::FileOp, "FileOp", Result::PosErrno, true},
    {guest::Call::OpenWithErrno, "OpenWithErrno", Result::NegErrno, true},
    {guest::Call::Spawn, "Spawn", Result::PosErrno, true},
    {guest::Call::Wait, "Wait", Result::NegErrno, true},
    {guest::Call::Fork, "Fork", Result::NegErrno, true},
    {guest::Call::Execve, "Execve", Result::NegErrno, false},
    {guest::Call::LegacySpawn, "LegacySpawn", Result::PosErrno, true},
    {guest::Call::Execv, "Execv", Result::NegErrno, false},
    {guest::Call::Dup2, "Dup2", Result::NegErrno, true},
    {guest::Call::Arc4Random, "Arc4Random", Result::Plain, true},
    {guest::Call::Pipe, "Pipe", Result::NegErrno, true},
    {guest::Call::ThreadCreate, "ThreadCreate", Result::NegErrno, true},
    {guest::Call::FutexWait, "FutexWait", Result::Plain, false},
    {guest::Call::FutexWake, "FutexWake", Result::Plain, true},
    {guest::Call::ThreadYield, "ThreadYield", Result::Plain, false},
    {guest::Call::ThreadExit, "ThreadExit", Result::Plain, false},
    {guest::Call::Clock, "Clock", Result::Plain, true},
    {guest::Call::HostInfo, "HostInfo", Result::Plain, true},
    {guest::Call::TerminalInfo, "TerminalInfo", Result::Plain, true},
};

const CallInfo* findCall(uint64_t num) {
  for (const CallInfo& c : CALLS) {
    if (c.num == num) {
      return &c;
    }
  }

  return nullptr;
}

// Darwin errno values (the guest sees these, not the Linux ones).
const char* errnoName(int64_t e) {
  static const char* const NAMES[] = {
      nullptr,       "EPERM",   "ENOENT",     "ESRCH",     "EINTR",   "EIO",     "ENXIO",
      "E2BIG",       "ENOEXEC", "EBADF",      "ECHILD",    "EDEADLK", "ENOMEM",  "EACCES",
      "EFAULT",      "ENOTBLK", "EBUSY",      "EEXIST",    "EXDEV",   "ENODEV",  "ENOTDIR",
      "EISDIR",      "EINVAL",  "ENFILE",     "EMFILE",    "ENOTTY",  "ETXTBSY", "EFBIG",
      "ENOSPC",      "ESPIPE",  "EROFS",      "EMLINK",    "EPIPE",   "EDOM",    "ERANGE",
      "EAGAIN",      "EINPROGRESS"};

  if (e > 0 && e < (int64_t)(sizeof NAMES / sizeof NAMES[0])) {
    return NAMES[e];
  }

  switch (e) {
    case 45:
      return "ENOTSUP";
    case 62:
      return "ELOOP";
    case 63:
      return "ENAMETOOLONG";
    case 66:
      return "ENOTEMPTY";
    case 84:
      return "EOVERFLOW";
  }

  return nullptr;
}

std::string errnoText(int64_t e) {
  const char* n = errnoName(e);
  return n ? fmt("%s (%lld)", n, (long long)e) : fmt("errno %lld", (long long)e);
}

// A string argument: quoted, escaped, cut after 48 characters.
std::string quoted(Memory& m, uint64_t addr) {
  const size_t LIMIT = 48;
  std::string out = "\"";
  bool cut = false;

  for (size_t i = 0;; i++) {
    uint8_t c;

    if (!m.read(addr + i, &c, 1)) {
      return i ? out + "\"?" : fmt("0x%llx", (unsigned long long)addr);
    }

    if (!c) {
      break;
    }

    if (i == LIMIT) {
      cut = true;
      break;
    }

    if (c == '"' || c == '\\') {
      out += '\\';
      out += (char)c;
    } else if (c == '\n') {
      out += "\\n";
    } else if (c == '\t') {
      out += "\\t";
    } else if (c < 0x20 || c >= 0x7f) {
      out += fmt("\\x%02x", c);
    } else {
      out += (char)c;
    }
  }

  return out + (cut ? "\"..." : "\"");
}

std::string hex(uint64_t v) {
  return fmt("0x%llx", (unsigned long long)v);
}

std::string dec(int64_t v) {
  return fmt("%lld", (long long)v);
}

// Darwin open flags (the values of host.h).
std::string openFlags(uint64_t f) {
  static const char* const ACCESS[] = {"O_RDONLY", "O_WRONLY", "O_RDWR", "O_ACCMODE?"};
  std::string s = ACCESS[f & 3];
  const struct {
    uint64_t bit;
    const char* name;
  } BITS[] = {{darwin::Append, "O_APPEND"},
              {darwin::Create, "O_CREAT"},
              {darwin::Truncate, "O_TRUNC"},
              {darwin::Exclusive, "O_EXCL"}};
  uint64_t rest = f & ~3ull;

  for (auto& b : BITS) {
    if (rest & b.bit) {
      s += std::string("|") + b.name;
      rest &= ~b.bit;
    }
  }

  return rest ? s + "|" + hex(rest) : s;
}

// The selectors of FileInfo and FileOp: keep in sync with syscalls/files.cpp.
const char* const INFO_NAMES[] = {"Stat",    "Lstat",          "Fstat",          "Access",
                                  "Realpath", "GetCwd",        "Pread",          "ExecutablePath",
                                  "DescriptorPath", "Math",    "Gmtime"};
const char* const OP_NAMES[] = {"Pread",    "Pwrite", "Ftruncate", "Rename",   "Chmod",
                                "Fchmod",   "Truncate", "Utimensat", "Rmdir"};

template <size_t N>
std::string selector(const char* const (&names)[N], uint64_t v) {
  return v < N ? names[v] : hex(v);
}

} // namespace

void Syscalls::dispatchTraced() {
  Memory& m = machine.mem();
  const ArchInfo& ai = machine.arch();
  const uint64_t num = machine.reg(R_NUM);
  const uint64_t r0 = machine.reg(R_A0);
  const uint64_t r1 = machine.reg(R_A1);
  const uint64_t r2 = machine.reg(R_A2);
  FILE* out = machine.traceOut;
  const uint64_t tid = machine.sched.currentId();
  const CallInfo* info = findCall(num);
  const uint64_t wmask = ai.ws == 4 ? 0xffffffffull : ~0ull;
  auto sint = [&](uint64_t v) { return dec(ai.ws == 4 ? (int64_t)(int32_t)v : (int64_t)v); };
  auto ptr = [&](uint64_t v) { return hex(v & wmask); };
  auto size = [&](uint64_t v) { return dec((int64_t)(v & wmask)); };
  auto fd = [&](uint64_t v) { return dec((int32_t)v); };
  auto path = [&](uint64_t v) { return quoted(m, v); };
  std::string name, args;

  if (!info) { // an unknown number: the dispatcher will refuse it
    fprintf(out, "[%llu] %s(%s, %s, %s)\n", (unsigned long long)tid, hex(num).c_str(),
            ptr(r0).c_str(), ptr(r1).c_str(), ptr(r2).c_str());
    fflush(out);
    dispatchCall();
    return;
  }

  name = info->name;

  switch (num) {
    case guest::Call::Exit:
      args = fd(r0);
      break;

    case guest::Call::Read:
    case guest::Call::Write:
      args = fd(r0) + ", " + ptr(r1) + ", " + size(r2);
      break;

    case guest::Call::Open:
    case guest::Call::OpenWithErrno:
      args = path(r0) + ", " + openFlags(r1) + ", " + fmt("%#o", (unsigned)(r2 & 0777));
      break;

    case guest::Call::Close:
      args = fd(r0);
      break;

    case guest::Call::Unlink:
      args = path(r0);
      break;

    case guest::Call::Mmap:
    case guest::Call::MmapLow:
      args = ptr(r0) + ", " + size(r1);
      break;

    case guest::Call::Madvise:
      args = ptr(r0) + ", " + size(r1) + ", " + std::to_string(r2);
      break;

    case guest::Call::Munmap:
      args = ptr(r0) + ", " + size(r1);
      break;

    case guest::Call::Seek: {
      uint64_t off = ai.reg64 ? r1 : (r2 | (machine.reg(R_A3) << 32));
      uint64_t whence = ai.reg64 ? r2 : r1;
      args = fd(r0) + ", " + dec((int64_t)off) + ", " + dec((int64_t)whence);
      break;
    }

    case guest::Call::FileInfo: {
      args = selector(INFO_NAMES, r2);

      switch (r2) {
        case 0: // Stat, Lstat
        case 1:
          args += ", " + path(r0) + ", " + ptr(r1);
          break;

        case 2: // Fstat
        case 8: // DescriptorPath
          args += ", " + fd(r0) + ", " + ptr(r1);
          break;

        case 3: // Access
          args += ", " + path(r0) + ", " + dec(r1 & 7);
          break;

        case 4: // Realpath
          args += ", " + path(r0) + ", " + ptr(r1);
          break;

        case 6: { // Pread: block of fd, offset, count
          int64_t a[3];

          if (m.read(r0, a, 24)) {
            args += ", " + dec(a[0]) + ", " + ptr(r1) + ", " + dec(a[2]) + ", " + dec(a[1]);
          } else {
            args += ", " + ptr(r0) + ", " + ptr(r1);
          }

          break;
        }

        case 9: // Math
          args += ", " + dec(r0);
          break;

        default: // GetCwd, ExecutablePath, Gmtime
          args += ", " + ptr(r0) + ", " + ptr(r1);
          break;
      }

      break;
    }

    case guest::Call::FileOp: {
      int64_t b[6];

      if (!m.read(r0, b, 48)) {
        args = ptr(r0);
        break;
      }

      args = selector(OP_NAMES, (uint64_t)b[0]);

      switch (b[0]) {
        case 0: // Pread
        case 1: // Pwrite
          args += ", " + dec(b[1]) + ", " + ptr(b[2]) + ", " + dec(b[3]) + ", " + dec(b[4]);
          break;

        case 2: // Ftruncate
          args += ", " + dec(b[1]) + ", " + dec(b[4]);
          break;

        case 3: // Rename
          args += ", " + path(b[2]) + ", " + path(b[3]);
          break;

        case 4: // Chmod
          args += ", " + path(b[2]) + ", " + fmt("%#o", (unsigned)(b[4] & 07777));
          break;

        case 5: // Fchmod
          args += ", " + dec(b[1]) + ", " + fmt("%#o", (unsigned)(b[4] & 07777));
          break;

        case 6: // Truncate
          args += ", " + path(b[2]) + ", " + dec(b[4]);
          break;

        case 7: // Utimensat: times in ns, -1 now, -2 unchanged
          args += ", " + path(b[2]) + ", " + dec(b[3]) + ", " + dec(b[4]);
          break;

        case 8: // Rmdir
          args += ", " + path(b[2]);
          break;

        default:
          break;
      }

      break;
    }

    case guest::Call::Spawn: { // block: path, argv, envp, actions, pid pointer
      uint64_t q[5];
      args = m.read(r0, q, 40) ? path(q[0]) + ", " + ptr(q[1]) : ptr(r0);
      break;
    }

    case guest::Call::LegacySpawn: // (pid*, path, actions)
      args = ptr(r0) + ", " + path(r1) + ", " + ptr(r2);
      break;

    case guest::Call::Execv:
      args = path(r0) + ", " + ptr(r1);
      break;

    case guest::Call::Execve:
      args = path(r0) + ", " + ptr(r1) + ", " + ptr(r2);
      break;

    case guest::Call::Wait:
      args = fd(r0) + ", " + ptr(r1) + ", " + dec(r2 & 0xffffffffull);
      break;

    case guest::Call::Dup2:
      args = fd(r0) + ", " + fd(r1);
      break;

    case guest::Call::Pipe:
      args = ptr(r0);
      break;

    case guest::Call::VmAllocate:
      args = ptr(r0) + ", " + size(r1);
      break;

    case guest::Call::VmDeallocate:
      args = ptr(r0) + ", " + size(r1);
      break;

    case guest::Call::VmRemap:
    case guest::Call::ThreadCreate:
      args = ptr(r0);
      break;

    case guest::Call::FutexWait: // address, expected value, microseconds or -1
      args = ptr(r0) + ", " + sint(r1) + ", " + sint(r2);
      break;

    case guest::Call::FutexWake: // address, number of threads or -1
      args = ptr(r0) + ", " + sint(r1);
      break;

    case guest::Call::Clock: // 0 realtime, 1 monotonic, 2 CPU time of the process, 3 of the thread
    case guest::Call::HostInfo: // 0 number of CPUs, 1 fixed clock
    case guest::Call::TerminalInfo: // fd
      args = dec(r0);
      break;

    default: // Abort, GetPid, GetPpid, Fork, Arc4Random, ThreadYield, ThreadExit
      break;
  }

  std::string line = fmt("[%llu] ", (unsigned long long)tid) + name + "(" + args + ")";

  if (!info->returns) {
    fprintf(out, "%s\n", line.c_str());
    fflush(out);
  }

  dispatchCall();

  if (info->returns || num == guest::Call::Execv || num == guest::Call::Execve) {
    // An exec that comes back has failed.
    int64_t v = (int64_t)machine.reg(R_RET);
    std::string res;

    if (ai.ws == 4 && num != guest::Call::Seek) {
      v = (int32_t)v;
    }

    switch (info->result) {
      case Result::Minus1:
        if (num == guest::Call::Seek && !ai.reg64) {
          v = (int64_t)((uint32_t)v | (machine.reg(R_A1) << 32));
        }

        res = dec(v);
        break;

      case Result::Address:
        res = v == -1 ? dec(v) : hex((uint64_t)v);
        break;

      case Result::NegErrno:
        res = v < 0 ? "-1 " + errnoText(-v) : dec(v);
        break;

      case Result::PosErrno:
        res = v == 0 ? "0" : dec(-1) + " " + errnoText(v);
        break;

      case Result::Kern:
        res = v == 0 ? "0" : v == 3 ? "KERN_NO_SPACE (3)"
                           : v == 4 ? "KERN_INVALID_ARGUMENT (4)"
                                    : dec(v);
        break;

      default:
        res = dec(v);
        break;
    }

    // Results that carry a value in memory.
    if (v == 0 && num == guest::Call::VmAllocate) {
      uint64_t addr = 0;

      if (m.read(r0, &addr, ai.ws)) {
        res += " (" + hex(addr) + ")";
      }
    } else if (v == 0 && num == guest::Call::FileOp) { // pread and pwrite: the byte count
      int64_t b[6], n;

      if (m.read(r0, b, 48) && (b[0] == 0 || b[0] == 1) && m.read(r0 + 40, &n, 8)) {
        res += " (" + dec(n) + " bytes)";
      }
    }

    fprintf(out, "%s = %s\n", line.c_str(), res.c_str());
    fflush(out);
  }
}
