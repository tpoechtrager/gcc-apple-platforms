#include "core/machine.h"
#include "host.h"
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <fcntl.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

// With --trace the same call runs inside dispatchTraced (syscalls/trace.cpp).
void Syscalls::dispatch() {
  if (machine.traceOut) {
    dispatchTraced();
    return;
  }

  dispatchCall();
}

void Syscalls::dispatchCall() {
  Memory& m = machine.mem();
  const uint64_t num = machine.reg(R_NUM);
  const uint64_t r0 = machine.reg(R_A0);
  const uint64_t r1 = machine.reg(R_A1);
  const uint64_t r2 = machine.reg(R_A2);

  if (Scheduler::isThreadCall(num)) {
    machine.sched.syscall(num, r0, r1);
    return;
  }

  switch (num) {
    case guest::Call::Exit: // exit(status)
      machine.exitStatus = (int)(r0 & 0xff);
      machine.cpu().stop();
      return;

    case guest::Call::Abort: { // abort
      if (machine.traceOut) {
        FILE* out = machine.traceOut;
        fprintf(out, "abort %s\n", machine.where().c_str());
        uint64_t fp = machine.reg(R_FP);
        bool w32 = !machine.arch().reg64; // ARM32: frame pointer r7, two 4 byte words per frame

        for (int i = 0; i < 32; i++) {
          uint64_t fr[2];

          if (w32) {
            uint32_t f32[2];

            if (!m.read(fp, f32, 8)) {
              break;
            }

            fr[0] = f32[0];
            fr[1] = f32[1];
          } else if (!m.read(fp, fr, 16)) {
            break;
          }

          fprintf(out, "frame %#llx %#llx\n", (unsigned long long)fp, (unsigned long long)fr[1]);
          if (fr[0] <= fp) {
            break;
          }

          fp = fr[0];
        }

        fflush(out);
      }

      machine.exitStatus = EXIT_ABORT;
      machine.cpu().stop();
      return;
    }

    case guest::Call::Write: { // write(fd, buf, len): stdout, stderr and the files the program
                               // opened
      if (r0 != 1 && r0 != 2 && !files.count((int)r0)) {
        machine.setRet(-1);
        return;
      }

      Bytes data(r2);
      m.mustRead(r1, data.mutableData(), r2);
      ssize_t n;

      {
        Machine::HostWait unlocked(machine); // a write to a full pipe blocks
        n = write((int)r0, data.data(), data.size());
      }

      machine.setRet(n);
      return;
    }

    case guest::Call::Read: { // read(fd, buf, len): stdin and the files the program opened
      if (r0 != 0 && !files.count((int)r0)) {
        machine.setRet(-1);
        return;
      }

      Bytes data(r2);
      ssize_t n = 0;

      if (r2) {
        Machine::HostWait unlocked(machine);
        n = read((int)r0, data.mutableData(), r2);
      }

      if (n < 0) {
        machine.setRet(-1);
        return;
      }

      if (n) {
        m.mustWrite(r1, data.data(), n);
      }

      machine.setRet(n);
      return;
    }

    case guest::Call::Open:
    case guest::Call::OpenWithErrno: { // open(path, flags, mode): Darwin flag values, host file
                                       // system
      std::string path = m.cstring(r0);
      int fd = open(path.c_str(), hostOpenFlags(r1) | O_CLOEXEC, (mode_t)(r2 & 0777));

      if (fd < 0) {
        machine.setRet(num == guest::Call::OpenWithErrno ? -fileError(errno) : -1);
        return;
      }

      files.insert(fd);
      machine.setRet(fd);
      return;
    }

    case guest::Call::Close: // close(fd)
      if (files.count((int)r0)) {
        files.erase((int)r0);
        close((int)r0);
        machine.setRet(0);
      } else {
        machine.setRet(-1);
      }

      return;
    case guest::Call::Unlink: // unlink(path)
      machine.setRet(unlink(m.cstring(r0).c_str()) == 0 ? 0 : -1);
      return;

    case guest::Call::GetPid:
      machine.setRet(getpid());
      return;

    case guest::Call::GetPpid:
      machine.setRet(getppid());
      return;

    // Clang uses the low bits for temporary names, including response files
    // shared by concurrent driver processes.
    case guest::Call::Arc4Random: {
#ifdef __linux__
      uint32_t value;
      if (getentropy(&value, sizeof(value)) != 0) {
        throw Fail(EXIT_INTERNAL, "getentropy failed");
      }
      machine.setRet(value);
#else
      machine.setRet(arc4random());
#endif
      return;
    }

    case guest::Call::Seek: { // lseek(fd, offset, whence)
      if (!files.count((int)r0)) {
        machine.setRet(-1);

        if (!machine.arch().reg64) {
          machine.cpu().setReg(R_A1, 0xffffffff);
        }

        return;
      }

      int64_t off;
      uint64_t whence;

      if (machine.arch().reg64) {
        off = (int64_t)r1;
        whence = r2;
      } else {
        off = (int64_t)(r2 | (machine.reg(R_A3) << 32));
        whence = r1;
      } // the runtime normalizes off_t to r2:r3 and whence to r1

      off_t pos = lseek((int)r0, off, (int)whence);
      machine.setRet(pos);

      if (!machine.arch().reg64) {
        machine.cpu().setReg(R_A1, ((uint64_t)pos >> 32) & 0xffffffff);
      }

      return;
    }

    case guest::Call::FileInfo:
      sysStat(r0, r1, r2);
      return;

    case guest::Call::FileOp:
      sysFileops(r0);
      return;

    case guest::Call::Dup2: // dup2, including redirection before exec
      if ((r0 > 2 && !files.count((int)r0)) || r1 >= 0x80000000ull) {
        machine.setRet(-EBADF);
        return;
      }

      if (dup2((int)r0, (int)r1) < 0) {
        machine.setRet(-processError(errno));
        return;
      }

      if (r1 > 2) {
        files.insert((int)r1);
      }

      machine.setRet(r1);
      return;
    case guest::Call::Pipe: { // pipe(int[2]): both ends are host descriptors, closed on exec as for open
      int fds[2];
#ifdef __APPLE__ // no pipe2
      int rc = pipe(fds);

      if (rc == 0) {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
        fcntl(fds[1], F_SETFD, FD_CLOEXEC);
      }
#else
      int rc = pipe2(fds, O_CLOEXEC);
#endif

      if (rc < 0) {
        machine.setRet(-processError(errno));
        return;
      }

      int32_t out[2] = {fds[0], fds[1]};

      if (!m.write(r0, out, 8)) {
        close(fds[0]);
        close(fds[1]);
        machine.setRet(-EFAULT);
        return;
      }

      files.insert(fds[0]);
      files.insert(fds[1]);
      machine.setRet(0);
      return;
    }

    case guest::Call::Spawn:
      sysSpawn(r0);
      return;

    case guest::Call::Clock:
      sysClock(r0);
      return;

    case guest::Call::HostInfo:
      sysHostInfo(r0);
      return;

    case guest::Call::TerminalInfo:
      sysTerminalInfo(r0);
      return;

    case guest::Call::Wait: { // wait4(pid, status, options), no rusage
      int32_t pid = (int32_t)(r0 & 0xffffffff);

      if (r2 & ~3ull) {
        machine.setRet(-EINVAL);
        return;
      } // Darwin WNOHANG=1 and WUNTRACED=2 match Linux

      int status = 0;
      pid_t got;

      {
        Machine::HostWait unlocked(machine);
        got = waitpid(pid, &status, (int)r2);
      }

      if (got < 0) {
        machine.setRet(-processError(errno));
        return;
      }

      if (r1 && got) {
        int32_t s = status;
        m.mustWrite(r1, &s, 4);
      }

      machine.setRet(got);
      return;
    }

    case guest::Call::Fork: { // fork: the host child continues with a copy of the emulator state
      if (machine.cpu().realThreads()) { // the helper and its threads would not be copied
        machine.setRet(-darwin::NotSupported);
        return;
      }

      pid_t pid = fork();

      if (pid == 0) {
        machine.armWatchdog();
      }

      machine.setRet(pid < 0 ? -processError(errno) : pid);
      return;
    }

    case guest::Call::LegacySpawn:
      sysSpawnLegacy(r0, r1, r2);
      return;

    case guest::Call::Execv:
    case guest::Call::Execve: { // execv (the original guest environment) and execve(path, argv,
                                // envp)
      try {
        std::vector<std::string> env;

        if (num == guest::Call::Execv) {
          for (auto& kv : machine.options().env) {
            if (kv.find('=') != std::string::npos) {
              env.push_back(kv);
            }
          }
        } else {
          env = processEnv(r2);
        }

        startProcess(true, m.cstring(r0), pointerVector(r1), env, nullptr);
      } catch (std::system_error& e) {
        machine.setRet(-processError(e.code().value()));
      }

      return;
    }

    default:
      return memoryCall(num, r0, r1, r2);
  }
}
