#include "machine.h"
#include "syscalls/abi.h"

// Bridge the old statically linked macho-runtime/clang/clang-unsupported.c in memory only: match
// the complete ENOSYS stub (apart from the displacement of bl ___error). Newly linked programs use
// the ordinary macho-runtime/syscalls/sys*.S wrappers instead.
void Machine::installProcessStubs(const SymMap& syms) {
  if (!syms.count("_fork") || !syms.count("_execve") || !syms.count("_wait4")) {
    return;
  }

  auto hex = [](const char* s) {
    Bytes b;

    for (const char* p = s; *p;) {
      if (*p == ' ') {
        p++;
        continue;
      }

      b.push_back((uint8_t)strtol(std::string(p, 2).c_str(), nullptr, 16));
      p += 2;
    }

    return b;
  };
  Memory& m = mem();

  // Old LP64 startup computed envp as sp + 4*(argc+2). Use 8-byte slots.
  auto init = syms.find("___libc_init");
  bool a64 = ai->a64;

  if (ai->wide && init != syms.end()) {
    Bytes a(12), b(4);

    if (m.read(init->second, a.mutableData(), 12) && a == hex("080080d2 090080b9 0908098b") &&
        m.read(init->second + 20, b.mutableData(), 4) && b == hex("29210091")) {
      m.mustWrite(init->second + 8, hex("090c098b").data(), 4);  // add x9, x0, x9, lsl #3
      m.mustWrite(init->second + 20, hex("29410091").data(), 4); // add x9, x9, #16
    }
  }

  // The old _wait stub needs an argument shuffle before the same trap as _wait4.
  static const struct {
    const char* name;
    guest::Call call;
  } stubs[] = {
      {"_dup2", guest::Call::Dup2},
      {"_fork", guest::Call::Fork},
      {"_execve", guest::Call::Execve},
      {"_execv", guest::Call::Execv},
      {"_wait4", guest::Call::Wait},
      {"_wait", guest::Call::Wait},
      {"_posix_spawn", guest::Call::LegacySpawn},
  };

  for (auto& s : stubs) {
    auto it = syms.find(s.name);

    if (it == syms.end() || !it->second) {
      continue;
    }

    const auto number = static_cast<uint32_t>(s.call);
    uint64_t addr = it->second;
    Bytes head, tail, prefix, code;
    bool wait = !strcmp(s.name, "_wait");

    if (a64) {
      head = hex("fd7bbfa9 fd030091");
      tail = hex("c8098052 080000b9 00008012 fd7bc1a8 c0035fd6");

      // wait(status) -> wait4(-1, status, 0), then mov x16, #num; svc; ret
      if (wait) {
        prefix = hex("e10300aa 00008012 02008052");
      }

      uint32_t w[3] = {0xd2800010u | number << 5, 0xd4001001u, 0xd65f03c0u};

      for (uint32_t x : w) {
        for (int i = 0; i < 4; i++) {
          code.push_back((uint8_t)(x >> (8 * i)));
        }
      }
    } else if (addr & 1) {
      addr &= ~1ull;
      Bytes pad(2);
      bool padded = m.read(addr + 4, pad.mutableData(), 2) && pad == hex("82b0");
      head = hex("80b56f46");

      if (padded) {
        Bytes x = hex("82b0");
        head.insert(head.end(), x.begin(), x.end());
      }

      tail = hex("4e210160 4ff0ff30");
      if (padded) {
        Bytes x = hex("02b0");
        tail.insert(tail.end(), x.begin(), x.end());
      }

      {
        Bytes x = hex("80bd");
        tail.insert(tail.end(), x.begin(), x.end());
      }

      // Thumb: same argument shuffle, then movw r12, #num; svc; bx lr
      if (wait) {
        prefix = hex("0146 0020 c043 0022");
      }

      uint16_t w[4] = {0xf241, (uint16_t)(0x0c00 | (number & 255)), 0xdf80, 0x4770};

      for (uint16_t x : w) {
        for (int i = 0; i < 2; i++) {
          code.push_back((uint8_t)(x >> (8 * i)));
        }
      }
    } else {
      continue;
    }

    Bytes a(head.size()), b(tail.size());
    if (m.read(addr, a.mutableData(), a.size()) && a == head &&
        m.read(addr + head.size() + 4, b.mutableData(), b.size()) && b == tail) {
      Bytes c = prefix;
      c.insert(c.end(), code.begin(), code.end());
      m.mustWrite(addr, c.data(), c.size());
    }
  }
}
