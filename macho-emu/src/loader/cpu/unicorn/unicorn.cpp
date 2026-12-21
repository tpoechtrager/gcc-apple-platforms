#include "alignment.h"
#include "unicorn-api.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <map>
#include <memory>
#include <unicorn/unicorn.h>
#include <unicorn/arm.h>
#include <unicorn/x86.h>
#include "cpu/cpu.h"

namespace {

const UcApi* ucf; // set by makeUnicornCpu before the first use

// Fault table of Unicorn errors.
bool faultFor(uc_err e, Fault& f) {
  struct {
    uc_err e;
    int code;
    const char* text;
  } t[] = {
      {UC_ERR_INSN_INVALID, EXIT_UNDEFINED, "undefined instruction"},
      {UC_ERR_READ_UNMAPPED, EXIT_READ_FAULT, "read from unmapped memory"},
      {UC_ERR_WRITE_UNMAPPED, EXIT_WRITE_FAULT, "write to unmapped memory"},
      {UC_ERR_FETCH_UNMAPPED, EXIT_FETCH_FAULT, "instruction fetch from unmapped memory"},
      {UC_ERR_READ_PROT, EXIT_PROT_FAULT, "read from protected memory"},
      {UC_ERR_WRITE_PROT, EXIT_PROT_FAULT, "write to read-only memory"},
      {UC_ERR_FETCH_PROT, EXIT_PROT_FAULT, "instruction fetch from non-executable memory"},
      {UC_ERR_READ_UNALIGNED, EXIT_ALIGN_FAULT, "unaligned read"},
      {UC_ERR_WRITE_UNALIGNED, EXIT_ALIGN_FAULT, "unaligned write"},
      {UC_ERR_FETCH_UNALIGNED, EXIT_ALIGN_FAULT, "unaligned instruction fetch"},
      {UC_ERR_EXCEPTION, EXIT_OTHER_EXCEPTION, "CPU exception"},
  };

  for (auto& x : t) {
    if (x.e == e) {
      f.code = x.code;
      f.text = x.text;
      return true;
    }
  }

  f.code = EXIT_INTERNAL;
  f.text = std::string("emulator error: ") + ucf->strerror(e);
  return false;
}

class UnicornCpu : public Cpu {
public:
  UnicornCpu(ArchKind a, const CpuOptions& o, CpuHandler* h) : arch(a), opts(o), handler(h) {
    uc_err e;

    switch (a) {
      case ARCH_ARM64:
      case ARCH_ARM64_32:
        e = ucf->open(UC_ARCH_ARM64, UC_MODE_ARM, &uc);
        break;

      case ARCH_ARM32:
        e = ucf->open(UC_ARCH_ARM, UC_MODE_ARM, &uc);
        break;

      default:
        e = ucf->open(UC_ARCH_X86, UC_MODE_64, &uc);
        break;
    }

    if (e != UC_ERR_OK) {
      throw Fail(EXIT_INTERNAL, std::string("internal error: ") + ucf->strerror(e));
    }

    setModel(o.model);
    addHooks();
  }

  ~UnicornCpu() {
    ucf->close(uc);
  }

  struct Block {
    uint8_t* p;
    uint64_t size;
  };

  std::map<uint64_t, Block> blocks; // guest ranges that are host memory (mapFile)

  // ---- Memory ----
  bool map(uint64_t addr, uint64_t size, int prot) override {
    return ucf->mem_map(uc, addr, size, up(prot)) == UC_ERR_OK;
  }

  bool protect(uint64_t addr, uint64_t size, int prot) override {
    return ucf->mem_protect(uc, addr, size, up(prot)) == UC_ERR_OK;
  }

  bool unmap(uint64_t addr, uint64_t size) override {
    bool ok = ucf->mem_unmap(uc, addr, size) == UC_ERR_OK;

    if (ok) { // host blocks that overlap: free a block that is unmapped as a whole, forget the
              // others
      for (auto it = blocks.begin(); it != blocks.end();) {
        if (it->first < addr + size && addr < it->first + it->second.size) {
          if (addr <= it->first && it->first + it->second.size <= addr + size) {
            munmap(it->second.p, it->second.size);
          }

          it = blocks.erase(it);
        } else {
          ++it;
        }
      }
    }

    return ok;
  }

  bool mapFile(uint64_t addr, uint64_t size, int prot, const Bytes& d, uint64_t off,
               uint64_t filesize, bool guest_writes) override {
    uint8_t* p =
        size && !(addr & 4095) && !(size & 4095) ? hostBlock(d, off, filesize, size) : nullptr;
    if (!p) {
      return Memory::mapFile(addr, size, prot, d, off, filesize, guest_writes);
    }

    if (ucf->mem_map_ptr(uc, addr, size, up(prot), p) != UC_ERR_OK) {
      munmap(p, size);
      return false;
    }

    blocks[addr] = {p, size};
    return true;
  }

  uint8_t* hostPtr(uint64_t addr, size_t n, bool) override {
    auto it = blocks.upper_bound(addr);

    if (it == blocks.begin()) {
      return nullptr;
    }

    --it;
    return addr - it->first < it->second.size && n <= it->second.size - (addr - it->first)
               ? it->second.p + (addr - it->first)
               : nullptr;
  }

  bool read(uint64_t addr, void* buf, size_t n) override {
    return ucf->mem_read(uc, addr, buf, n) == UC_ERR_OK;
  }

  bool write(uint64_t addr, const void* buf, size_t n) override {
    return ucf->mem_write(uc, addr, buf, n) == UC_ERR_OK;
  }

  // ---- registers ----
  // R_PC of ARM32 carries the Thumb bit (bit 0) like the start address of uc_emu_start.
  uint64_t reg(Reg r) override {
    uint64_t v = 0;
    ucf->reg_read(uc, ucReg(r), &v);

    if (r == R_PC && arch == ARCH_ARM32) {
      uint32_t cpsr = 0;
      ucf->reg_read(uc, UC_ARM_REG_CPSR, &cpsr);
      v |= cpsr >> 5 & 1;
    }

    return v;
  }

  void setReg(Reg r, uint64_t v) override {
    if (r == R_PC && arch == ARCH_ARM32) {
      // Writing the PC register resets the Thumb state in Unicorn, so write the PC first and the
      // CPSR after it.
      uint64_t pc = v & ~1ull;
      ucf->reg_write(uc, ucReg(r), &pc);
      uint32_t cpsr = 0;
      ucf->reg_read(uc, UC_ARM_REG_CPSR, &cpsr);
      cpsr = (cpsr & ~0x0600fc20u) | (uint32_t)(v & 1) << 5; // ARM or Thumb state, no IT block
      ucf->reg_write(uc, UC_ARM_REG_CPSR, &cpsr);
      return;
    }

    ucf->reg_write(uc, ucReg(r), &v);
  }

  void initState() override {
    switch (arch) { // VFP and NEON for ARM32 (CPACR, FPEXC), nothing for x86_64
      case ARCH_X86_64:
        break;
      case ARCH_ARM32: {
        uint32_t v = 0;
        ucf->reg_read(uc, UC_ARM_REG_C1_C0_2, &v);
        v |= 0xf << 20;
        ucf->reg_write(uc, UC_ARM_REG_C1_C0_2, &v);
        v = 0x40000000;
        ucf->reg_write(uc, UC_ARM_REG_FPEXC, &v);
        break;
      }

      default: {
        uint64_t v = 3 << 20; // FP and SIMD: CPACR_EL1 FPEN, full access
        ucf->reg_write(uc, UC_ARM64_REG_CPACR_EL1, &v);
      }
    }
  }

  void stop() override {
    ucf->emu_stop(uc);
  }

  bool takeRestart(uint64_t& pc) override {
    if (!restart) {
      return false;
    }

    pc = restart;
    restart = 0;
    return true;
  }

  bool run(uint64_t start, uint64_t until, uint64_t timeout_us, uint64_t count, Fault& f) override {
    pending.reset();
    restart = 0;

    // The time limit: one thread that sleeps until the deadline (Unicorn's own timer thread wakes
    // up all the time).
    struct Timer {
      std::mutex mu;
      std::condition_variable cv;
      bool done = false;
    };

    // A guest fork() in the middle of the run leaves the timer thread, and its wait on the condition
    // variable, in the parent. The child can neither join the thread nor destroy the variable (that waits
    // for the missing waiter), so it detaches the thread and leaks the Timer.
    Timer* t = timeout_us ? new Timer : nullptr;
    const pid_t owner = getpid();
    std::thread timer;

    if (t) {
      timer = std::thread([t, timeout_us, uc = uc] {
        std::unique_lock<std::mutex> lk(t->mu);

        if (!t->cv.wait_for(lk, std::chrono::microseconds(timeout_us), [t] { return t->done; })) {
          ucf->emu_stop(uc);
        }
      });
    }

    uc_err e = ucf->emu_start(uc, start, until, 0, count);

    if (t) {
      if (getpid() == owner) {
        {
          std::lock_guard<std::mutex> lk(t->mu);
          t->done = true;
        }

        t->cv.notify_one();
        timer.join();
        delete t;
      } else {
        timer.detach();
      }
    }

    if (pending) {
      std::unique_ptr<Fail> p = std::move(pending);
      throw *p;
    }

    if (e != UC_ERR_OK) {
      faultFor(e, f);
      return false;
    }

    return true;
  }

  Context contextSave() override {
    uc_context* c = nullptr;

    if (ucf->context_alloc(uc, &c) != UC_ERR_OK || ucf->context_save(uc, c) != UC_ERR_OK) {
      throw Fail(EXIT_INTERNAL, "internal error: contextSave");
    }

    return c;
  }

  void contextRestore(Context c) override {
    ucf->context_restore(uc, (uc_context*)c);
  }

  void contextFree(Context c) override {
    ucf->context_free((uc_context*)c);
  }

private:
  uc_engine* uc = nullptr;
  ArchKind arch;
  CpuOptions opts;
  CpuHandler* handler;
  uint64_t restart = 0;          // arm64_32: low half of a fetch address above 4 GB
  std::unique_ptr<Fail> pending; // a Fail raised in a hook: rethrown by run()

  static uint32_t up(int p) {
    return (p & MEM_R ? UC_PROT_READ : 0) | (p & MEM_W ? UC_PROT_WRITE : 0) |
           (p & MEM_X ? UC_PROT_EXEC : 0);
  }

  // The Unicorn register number for a role.
  int ucReg(Reg r) {
    switch (arch) {
      case ARCH_ARM32:
        switch (r) {
          case R_PC:
            return UC_ARM_REG_PC;
          case R_LR:
            return UC_ARM_REG_LR;
          case R_SP:
            return UC_ARM_REG_SP;
          case R_FP:
            return UC_ARM_REG_R7;
          case R_NUM:
            return UC_ARM_REG_R12;
          case R_A0:
          case R_RET:
            return UC_ARM_REG_R0;
          case R_A1:
            return UC_ARM_REG_R1;
          case R_A2:
            return UC_ARM_REG_R2;
          case R_A3:
            return UC_ARM_REG_R3;
          case R_CPSR:
            return UC_ARM_REG_CPSR;
          default:
            break;
        }

        break;
      case ARCH_X86_64:
        switch (r) {
          case R_PC:
            return UC_X86_REG_RIP;
          case R_LR:
          case R_SP:
            return UC_X86_REG_RSP;
          case R_FP:
            return UC_X86_REG_RBP;
          case R_NUM:
          case R_RET:
            return UC_X86_REG_RAX;
          case R_A0:
            return UC_X86_REG_RDI;
          case R_A1:
            return UC_X86_REG_RSI;
          case R_A2:
            return UC_X86_REG_RDX;
          case R_A3:
            return UC_X86_REG_R10;
          case R_A4:
            return UC_X86_REG_R8;
          case R_A5:
            return UC_X86_REG_R9;
          default:
            break;
        }

        break;
      default:
        switch (r) {
          case R_PC:
            return UC_ARM64_REG_PC;
          case R_LR:
            return UC_ARM64_REG_LR;
          case R_SP:
            return UC_ARM64_REG_SP;
          case R_FP:
            return UC_ARM64_REG_X29;
          case R_NUM:
            return UC_ARM64_REG_X16;
          case R_A0:
          case R_RET:
            return UC_ARM64_REG_X0;
          case R_A1:
            return UC_ARM64_REG_X1;
          case R_A2:
            return UC_ARM64_REG_X2;
          case R_A3:
            return UC_ARM64_REG_X3;
          case R_A4:
            return UC_ARM64_REG_X4;
          case R_A5:
            return UC_ARM64_REG_X5;
          default:
            break;
        }
    }

    throw Fail(EXIT_INTERNAL, "internal error: register not available");
  }

  void setModel(const std::string& m) {
    int model = -1;

    if (arch == ARCH_ARM32) {
      if (m == "a7") {
        model = UC_CPU_ARM_CORTEX_A7;
      } else if (m == "a8") {
        model = UC_CPU_ARM_CORTEX_A8;
      } else if (m == "a9") {
        model = UC_CPU_ARM_CORTEX_A9;
      } else if (m == "1176") {
        model = UC_CPU_ARM_1176;
      } else if (m == "a15") {
        model = UC_CPU_ARM_CORTEX_A15;
      }
    } else if (arch == ARCH_X86_64) {
      if (m == "haswell") {
        model = UC_CPU_X86_HASWELL;
      } else if (m == "skylake") {
        model = UC_CPU_X86_SKYLAKE_CLIENT;
      } else if (m == "nehalem") {
        model = UC_CPU_X86_NEHALEM;
      } else if (m == "qemu64") {
        model = UC_CPU_X86_QEMU64;
      }
    } else {
      if (m == "max") {
        model = UC_CPU_ARM64_MAX;
      } else if (m == "a72") {
        model = UC_CPU_ARM64_A72;
      } else if (m == "a57") {
        model = UC_CPU_ARM64_A57;
      } else if (m == "a53") {
        model = UC_CPU_ARM64_A53;
      }
    }

    if (model < 0) {
      throw Fail(EXIT_BAD_IMAGE, "--cpu " + m + " is not a processor of this architecture");
    }

    ucf->ctl(uc, UC_CTL_WRITE(UC_CTL_CPU_MODEL, 1), model);
  }

  static void onIntr(uc_engine* u, uint32_t intno, void* user) {
    UnicornCpu* c = (UnicornCpu*)user;

    try {
      c->handler->interrupt((int)intno);
    } catch (Fail& e) {
      c->pending.reset(new Fail(e));
      ucf->emu_stop(u);
    }
  }

  static void onMem64(uc_engine* u, uc_mem_type, uint64_t address, int, int64_t, void* user) {
    UnicornCpu* c = (UnicornCpu*)user;

    if ((address & 15) == 0) {
      return;
    }

    uint64_t pc = c->reg(R_PC);
    uint32_t insn;

    if (ucf->mem_read(u, pc, &insn, 4) != UC_ERR_OK) {
      return;
    }

    int need = needsAlignment64(insn);
    if (need && (address & (need - 1))) {
      c->pending.reset(
          new Fail(EXIT_ALIGN_FAULT, fmt("unaligned access to 0x%llx, pc=0x%llx lr=0x%llx",
                                         (unsigned long long)address, (unsigned long long)pc,
                                         (unsigned long long)c->reg(R_LR))));
      ucf->emu_stop(u);
    }
  }

  static void onSyscall(uc_engine* u,
                        void* user) { // x86_64 `syscall` (macho-runtime/syscalls/sys-x86_64.S)
    UnicornCpu* c = (UnicornCpu*)user;

    try {
      c->handler->syscallInsn();
    } catch (Fail& e) {
      c->pending.reset(new Fail(e));
      ucf->emu_stop(u);
    }
  }

  // arm64_32: Clang loads 4 byte constants with an 8 byte ldr and branches to the result (indirect
  // goto). The upper half is not part of the address: the hardware takes 32 bit addresses. Unicorn
  // does not, so a fetch from an address above 4 GB continues at its low half when that is mapped
  // (the run is started again there). Data accesses above 4 GB are still faults.
  static bool onFetchHigh(uc_engine* u, uc_mem_type, uint64_t address, int, int64_t, void* user) {
    UnicornCpu* c = (UnicornCpu*)user;
    uint64_t low = address & 0xffffffffull;

    if ((address >> 32) && low) {
      uint32_t t;

      if (ucf->mem_read(u, low, &t, 4) != UC_ERR_OK) {
        return false;
      }

      c->restart = low;
    }

    return false;
  }

  static void onMem32(uc_engine* u, uc_mem_type, uint64_t address, int, int64_t, void* user) {
    UnicornCpu* c = (UnicornCpu*)user;

    if ((address & 31) == 0) {
      return;
    }

    uint32_t pc, cpsr;
    ucf->reg_read(u, UC_ARM_REG_PC, &pc);
    ucf->reg_read(u, UC_ARM_REG_CPSR, &cpsr);
    uint8_t b[4];

    if (ucf->mem_read(u, pc, b, 4) != UC_ERR_OK) {
      return;
    }

    int hint, rn = 0;
    int need = needsAlignment32(b, cpsr & 0x20, hint, rn);
    uint32_t lr;
    ucf->reg_read(u, UC_ARM_REG_LR, &lr);

    if (hint) {
      uint32_t base;

      if (rn < 13) {
        ucf->reg_read(u, UC_ARM_REG_R0 + rn, &base);
      } else if (rn == 13) {
        ucf->reg_read(u, UC_ARM_REG_SP, &base);
      } else if (rn == 14) {
        base = lr;
      } else {
        base = pc;
      }

      if (base & (hint - 1)) {
        c->pending.reset(new Fail(
            EXIT_ALIGN_FAULT,
            fmt("alignment hint of %d bytes, base register r%d = 0x%08x, pc=0x%08x lr=0x%08x", hint,
                rn, base, pc, lr)));
        ucf->emu_stop(u);
      }

      return;
    }

    if (need && (address & (need - 1))) {
      c->pending.reset(
          new Fail(EXIT_ALIGN_FAULT, fmt("unaligned access to 0x%08x, pc=0x%08x lr=0x%08x",
                                         (unsigned)address, pc, lr)));
      ucf->emu_stop(u);
    }
  }

  void addHooks() {
    uc_hook h;
    ucf->hook_add(uc, &h, UC_HOOK_INTR, (void*)onIntr, this, 1, 0);

    if (arch == ARCH_X86_64) {
      ucf->hook_add(uc, &h, UC_HOOK_INSN, (void*)onSyscall, this, 1, 0, UC_X86_INS_SYSCALL);
    }

    if (arch == ARCH_ARM64_32) {
      ucf->hook_add(uc, &h, UC_HOOK_MEM_FETCH_UNMAPPED, (void*)onFetchHigh, this, 1, 0);
    }

    if (opts.checkAlign && (arch == ARCH_ARM64 || arch == ARCH_ARM64_32)) {
      ucf->hook_add(uc, &h, UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, (void*)onMem64, this, 1, 0);
    } else if (opts.checkAlign && arch == ARCH_ARM32) {
      ucf->hook_add(uc, &h, UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, (void*)onMem32, this, 1, 0);
    }
  }
};

} // namespace

std::unique_ptr<Cpu> makeUnicornCpu(ArchKind arch, const CpuOptions& o, CpuHandler* h) {
  ucf = loadUnicorn();
  return std::unique_ptr<Cpu>(new UnicornCpu(arch, o, h));
}
