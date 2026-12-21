#include "cpu/native/affinity.h"
#include "core/machine.h"
#include "host.h"
#include "support/path.h"
#include <cerrno>
#include <climits>
#include <fcntl.h>
#include <spawn.h>
#include <system_error>
#include <unistd.h>

extern char** environ;

std::vector<std::string> Syscalls::pointerVector(uint64_t addr) {
  std::vector<std::string> out;

  if (!addr) {
    return out;
  }

  for (int i = 0; i < 131072; i++) {
    uint64_t ptr =
        machine.mem().readWord(addr + (uint64_t)i * machine.arch().ws, machine.arch().ws);
    if (!ptr) {
      return out;
    }

    out.push_back(machine.mem().cstring(ptr));
  }

  throw std::system_error(E2BIG, std::generic_category());
}

std::vector<std::string> Syscalls::processEnv(uint64_t addr) {
  std::vector<std::string> out;

  for (auto& item : pointerVector(addr)) {
    size_t eq = item.find('=');

    if (eq != std::string::npos && eq > 0) {
      out.push_back(item);
    }
  }

  return out;
}

#ifndef __APPLE__
// Mach-O files, thin or universal, in either byte order.
static bool isMachO(const std::string& path) {
  uint8_t m[4];
  int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);

  if (fd < 0) {
    return false;
  }

  ssize_t n = read(fd, m, 4);
  close(fd);

  if (n != 4) {
    return false;
  }

  uint32_t v = (uint32_t)m[0] << 24 | (uint32_t)m[1] << 16 | (uint32_t)m[2] << 8 | m[3];
  return v == 0xfeedfaceu || v == 0xfeedfacfu || v == 0xcefaedfeu || v == 0xcffaedfeu ||
         v == 0xcafebabeu || v == 0xcafebabfu || v == 0xbebafecau || v == 0xbfbafecau;
}
#endif

// Starts another program. A Mach-O file (Clang's own executable for -cc1, or another tool of the
// toolchain) runs through this loader again, with the guest environment. Anything else, such as the
// ELF linker of the host or a script with a #! line, is started by the host as it is: the file
// actions, the guest environment, the working directory and the descriptors are the guest's. Returns the pid (spawn);
// exec returns only on failure. A failure is an errno in the exception.
int Syscalls::startProcess(bool exec, std::string path, std::vector<std::string> argv,
                           std::vector<std::string> env, const std::vector<SpawnAction>* actions) {
  std::string self = selfExePath();

#ifdef __APPLE__
  // A macOS host runs Mach-O files itself: only the program of this run is emulated again.
  char rp1[4096], rp2[4096];
  const bool again = realpath(path.c_str(), rp1) &&
                     realpath(machine.options().program.c_str(), rp2) && !strcmp(rp1, rp2);
#else
  const bool again = isMachO(path);
#endif

  if (!self.empty() && again) {
    std::vector<std::string> a = {self, "--timeout", fmt("%g", machine.options().timeout)};

    if (machine.options().fixedClock) {
      a.push_back("--fixed-clock");
    }

    // Clang may launch itself for -cc1. Keep that compilation on the same backend.
    if (machine.options().native) {
      a.push_back("--native");

      if (machine.options().greenThreads) {
        a.push_back("--green-threads");
      }
    }

    for (auto& kv : env) {
      a.push_back("--env");
      a.push_back(kv);
    }

    for (auto& dd : machine.options().libDir) {
      a.push_back("--lib-dir");
      a.push_back(dd);
    }

    a.push_back("--");
    a.push_back(path);
    a.insert(a.end(), argv.begin() + (argv.empty() ? 0 : 1), argv.end());
    argv = a;
    path = self;
  }

  if (machine.traceOut) {
    std::string s;

    for (size_t i = 0; i < argv.size() && i < 6; i++) {
      s += (i ? ", " : "") + ("'" + argv[i] + "'");
    }

    fprintf(machine.traceOut, "launch %s [%s]\n", path.c_str(), s.c_str());
    fflush(machine.traceOut);
  }

  std::vector<char*> av, ev;

  for (auto& s : argv) {
    av.push_back(const_cast<char*>(s.c_str()));
  }

  av.push_back(nullptr);

  for (auto& s : env) {
    ev.push_back(const_cast<char*>(s.c_str()));
  }

  ev.push_back(nullptr);

#ifdef __linux__
  native::RunnerAffinity::ForSpawn affinity;
#endif

  if (exec) {
    if (machine.cpu().realThreads()) { // no thread of the helper may outlive the program that this replaces
      if (access(path.c_str(), X_OK) != 0) {
        throw std::system_error(errno, std::generic_category());
      }

      machine.cpu().shutdown();
    }

    execve(path.c_str(), av.data(), ev.data());

    if (machine.cpu().realThreads()) {
      fprintf(stderr, "emu-run: execve %s failed after the helper ended: %s\n", path.c_str(),
              strerror(errno));
      _exit(EXIT_INTERNAL);
    }

    throw std::system_error(errno, std::generic_category());
  }

  posix_spawn_file_actions_t fa;
  posix_spawn_file_actions_init(&fa);

  if (actions) {
    for (auto& a : *actions) {
      if (a.kind == Action::Dup2) {
        posix_spawn_file_actions_adddup2(&fa, a.fd, a.arg);
      } else if (a.kind == Action::Open) {
        posix_spawn_file_actions_addopen(&fa, a.fd, a.path.c_str(), a.arg, (mode_t)a.mode);
      } else {
        posix_spawn_file_actions_addclose(&fa, a.fd);
      }
    }
  }

  pid_t pid;
  int rc = posix_spawn(&pid, path.c_str(), &fa, nullptr, av.data(), ev.data());
  posix_spawn_file_actions_destroy(&fa);

  if (rc) {
    throw std::system_error(rc, std::generic_category());
  }

  return pid;
}

// posix_spawn: fixed-width guest request
void Syscalls::sysSpawn(uint64_t r0) {
  Memory& m = machine.mem();

  try {
    uint64_t q[5];
    uint32_t cf[2];
    m.mustRead(r0, q, 40);
    m.mustRead(r0 + 40, cf, 8);
    uint64_t path = q[0], argvp = q[1], envp = q[2], actionsp = q[3], pidp = q[4];
    uint32_t count = cf[0], flags = cf[1];

    if (count > 4096 || (flags & ~1u)) {
      throw std::system_error(EINVAL, std::generic_category());
    }

    auto argv = pointerVector(argvp);
    auto env = processEnv(envp);
    std::vector<SpawnAction> actions;

    for (uint32_t i = 0; i < count; i++) {
      uint32_t k[4];
      uint64_t ap;
      m.mustRead(actionsp + i * 24ull, k, 16);
      m.mustRead(actionsp + i * 24ull + 16, &ap, 8);
      const auto action = static_cast<Action>(k[0]);

      if (action == Action::Dup2) {
        actions.push_back(SpawnAction{action, (int)k[1], (int)k[2], 0, ""});
      } else if (action == Action::Open) {
        actions.push_back(
            SpawnAction{action, (int)k[1], hostOpenFlags(k[2]), (int)k[3], m.cstring(ap)});
      } else if (action == Action::Close) {
        actions.push_back(SpawnAction{action, (int)k[1], 0, 0, ""});
      } else {
        throw std::system_error(EINVAL, std::generic_category());
      }
    }

    std::string program = m.cstring(path);
    int pid = -1;

    if ((flags & 1) && program.find('/') == std::string::npos) {
      int failure = 0;
      std::string pathenv = "/bin:/usr/bin";

      for (auto& kv : env) {
        if (kv.compare(0, 5, "PATH=") == 0) {
          pathenv = kv.substr(5);
        }
      }

      size_t i = 0;

      for (;;) {
        size_t j = pathenv.find(':', i);
        std::string dir = pathenv.substr(i, j == std::string::npos ? std::string::npos : j - i);

        try {
          pid =
              startProcess(false, joinPath(dir.empty() ? "." : dir, program), argv, env, &actions);
          failure = 0;
          break;
        } catch (std::system_error& e) {
          int en = e.code().value();

          if (en != ENOENT && en != ENOTDIR && en != EACCES) {
            throw;
          }

          if (!failure || en == EACCES) {
            failure = en;
          }
        }

        if (j == std::string::npos) {
          throw std::system_error(failure ? failure : ENOENT, std::generic_category());
        }

        i = j + 1;
      }
    } else {
      pid = startProcess(false, program, argv, env, &actions);
    }

    if (pidp) {
      int32_t p32 = pid;
      m.mustWrite(pidp, &p32, 4);
    }

    machine.setRet(0);
  } catch (std::system_error& e) {
    machine.setRet(processError(e.code().value()));
  }
}

// legacy posix_spawn(pid*, path, actions, attr, argv, envp)
void Syscalls::sysSpawnLegacy(uint64_t r0, uint64_t r1, uint64_t r2) {
  Memory& m = machine.mem();
  uint64_t attr, argvp, envp;

  if (machine.arch().reg64) {
    attr = machine.reg(R_A3);
    argvp = machine.reg(R_A4);
    envp = machine.reg(R_A5);
  } else {
    attr = machine.reg(R_A3);
    argvp = m.readWord(machine.reg(R_SP), 4);
    envp = m.readWord(machine.reg(R_SP) + 4, 4);
  }

  if (r2 || attr) {
    machine.setRet(darwin::NotSupported);
    return;
  } // ENOTSUP

  try {
    int pid = startProcess(false, m.cstring(r1), pointerVector(argvp), processEnv(envp), nullptr);

    if (r0) {
      int32_t p32 = pid;
      m.mustWrite(r0, &p32, 4);
    }

    machine.setRet(0);
  } catch (std::system_error& e) {
    machine.setRet(processError(e.code().value()));
  }
}
