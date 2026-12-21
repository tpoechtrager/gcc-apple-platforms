
// The memory of the guest. Implemented by the CPU runners.
#pragma once
#include "core/arch.h"

enum { MEM_R = 1, MEM_W = 2, MEM_X = 4, MEM_ALL = 7 };

class Memory {
public:
  virtual ~Memory() {}

  // Addresses and sizes are multiples of 4 KB. map fails when the range overlaps a mapping.
  virtual bool map(uint64_t addr, uint64_t size, int prot) = 0;
  virtual bool protect(uint64_t addr, uint64_t size, int prot) = 0;
  virtual bool unmap(uint64_t addr, uint64_t size) = 0;
  virtual bool read(uint64_t addr, void* buf, size_t n) = 0;
  virtual bool write(uint64_t addr, const void* buf, size_t n) = 0;

  // Map ADDR..ADDR+SIZE (read/write bytes of the file D, OFF bytes into D, FILESIZE of them, zeros
  // after them). The contents are a private copy: nothing reaches the file. GUEST_WRITES: the
  // program will write the range (a runner that keeps the file pages apart from this process, as
  // the native one, then copies them). The default maps and writes; runners map the file.
  virtual bool mapFile(uint64_t addr, uint64_t size, int prot, const Bytes& d, uint64_t off,
                       uint64_t filesize, bool guest_writes);

  // A pointer to the N bytes at ADDR in this process, valid until the range is unmapped, or null
  // when there is none (the caller then reads and writes through read/write). WRITE: the caller
  // will modify the bytes.
  virtual uint8_t* hostPtr(uint64_t, size_t, bool) {
    return nullptr;
  }

  // The contents of ADDR..ADDR+SIZE are not needed: read zeros from now on, and give the pages back to the host
  // if the runner can. False when part of the range is not mapped.
  virtual bool discard(uint64_t addr, uint64_t size);

  // The same, but an error is an internal error of the loader.
  void mmapOrDie(uint64_t addr, uint64_t size, int prot);
  void mustRead(uint64_t addr, void* buf, size_t n);
  void mustWrite(uint64_t addr, const void* buf, size_t n);
  Bytes readBytes(uint64_t addr, size_t n);

  void writeBytes(uint64_t addr, const Bytes& b) {
    mustWrite(addr, b.data(), b.size());
  }

  uint64_t readWord(uint64_t addr, int n); // n = 4 or 8 bytes
  void writeWord(uint64_t addr, uint64_t v, int n);
  std::string cstring(uint64_t addr); // up to 4096 bytes
};
