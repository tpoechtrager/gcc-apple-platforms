#pragma once
#include "support/bytes.h"

inline uint64_t roundup(uint64_t x, uint64_t page = 0x1000) {
  return (x + page - 1) & ~(page - 1);
}

// Address space of the guest.
const uint64_t PAGE = 0x1000;
const uint64_t PAGE64 = 0x4000; // arm64 page size of Darwin: mmap, vm_allocate, getpagesize
const uint64_t STACK_TOP = 0x70000000;
extern uint64_t g_stack_size; // default 4 MB, --stack-mb changes it
// mmap of every guest below 4 GB. 64-bit guests use it only for what must lie below 4 GB (the stacks of
// the threads, see emu_map_low); their other mappings come from HEAP64_BASE to HEAP64_LIMIT.
const uint64_t HEAP_BASE = 0x20000000;
const uint64_t HEAP_LIMIT = 0x60000000;
// Above the dylibs of a 64-bit program (from 0x300000000) and below the area of the native helper
// (0x4000000000). Untouched pages cost no memory.
const uint64_t HEAP64_BASE = 0x1000000000ull;
const uint64_t HEAP64_LIMIT = 0x3f00000000ull;
const uint64_t VM_BASE = 0x60000000; // vm_allocate and vm_remap, up to the stack
const uint64_t VM_LIMIT = 0x68000000;
const uint64_t CLREX_STUB =
    0x7fff0000; // a page with one clrex instruction (threads: clear the exclusive monitor)

inline bool inHeap(uint64_t a) {
  return (HEAP_BASE <= a && a < HEAP_LIMIT) || (HEAP64_BASE <= a && a < HEAP64_LIMIT);
}

enum ArchKind { ARCH_ARM32, ARCH_ARM64, ARCH_ARM64_32, ARCH_X86_64 };

struct ArchInfo {
  ArchKind kind;
  const char* name;
  bool wide; // 8 byte pointers (arm64, x86_64)
  bool a64;  // AArch64 code (arm64, arm64_32)
  bool x86;
  bool reg64;    // 64 bit registers
  int ws;        // size of a pointer, vm_address_t and size_t of the guest
  uint64_t page; // page size of the guest for mmap, vm_allocate
  uint64_t mask; // results go to a register of this width
};

inline const ArchInfo& archInfo(ArchKind k) {
  static const ArchInfo t[] = {
      {ARCH_ARM32, "armv7", false, false, false, false, 4, PAGE, 0xffffffffull},
      {ARCH_ARM64, "arm64", true, true, false, true, 8, PAGE64, ~0ull},
      {ARCH_ARM64_32, "arm64_32", false, true, false, true, 4, PAGE64, ~0ull},
      {ARCH_X86_64, "x86_64", true, false, true, true, 8, PAGE, ~0ull},
  };
  return t[k];
}

// Mach-O CPU subtypes for 32-bit ARM slices.
enum ArmSubtype { ARM_V6 = 6, ARM_V7 = 9, ARM_V7S = 11, ARM_V7K = 12 };

struct CpuModel {
  const char* name;
  ArchKind kind;

  // Only used when readImage needs a 32-bit ARM fallback slice.
  ArmSubtype subtype = ARM_V7;
};

const CpuModel* findCpuModel(const std::string& name);
