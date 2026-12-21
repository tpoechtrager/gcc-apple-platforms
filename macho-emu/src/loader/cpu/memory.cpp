#include "cpu/memory.h"

uint64_t g_stack_size = 0x400000;

void Memory::mmapOrDie(uint64_t addr, uint64_t size, int prot) {
  if (!map(addr, size, prot)) {
    throw Fail(EXIT_INTERNAL, fmt("internal error: cannot map 0x%llx bytes at 0x%llx",
                                  (unsigned long long)size, (unsigned long long)addr));
  }
}

void Memory::mustRead(uint64_t addr, void* buf, size_t n) {
  if (n && !read(addr, buf, n)) {
    throw Fail(EXIT_INTERNAL, fmt("internal error: UcError('Invalid memory read') at 0x%llx",
                                  (unsigned long long)addr));
  }
}

void Memory::mustWrite(uint64_t addr, const void* buf, size_t n) {
  if (n && !write(addr, buf, n)) {
    throw Fail(EXIT_INTERNAL, fmt("internal error: UcError('Invalid memory write') at 0x%llx",
                                  (unsigned long long)addr));
  }
}

Bytes Memory::readBytes(uint64_t addr, size_t n) {
  Bytes b(n);
  mustRead(addr, b.mutableData(), n);
  return b;
}

uint64_t Memory::readWord(uint64_t addr, int n) {
  uint64_t v = 0;
  mustRead(addr, &v, n);
  return v;
}

void Memory::writeWord(uint64_t addr, uint64_t v, int n) {
  mustWrite(addr, &v, n);
}

std::string Memory::cstring(uint64_t addr) {
  std::string out;

  while (out.size() < 4096) {
    uint8_t c;
    mustRead(addr + out.size(), &c, 1);

    if (!c) {
      break;
    }

    out.push_back((char)c);
  }

  return out;
}

uint8_t* hostBlock(const Bytes& d, uint64_t off, uint64_t filesize, uint64_t size) {
  if (!d.mapped() || filesize > size || off + filesize > d.size()) {
    return nullptr;
  }

  uint64_t foff = d.fileOff() + off;
  if (foff % 4096) {
    return nullptr;
  }

  void* p = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) {
    return nullptr;
  }

  uint64_t fp = filesize & ~4095ull;
  if (fp &&
      mmap(p, fp, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED, d.fd(), foff) == MAP_FAILED) {
    munmap(p, size);
    return nullptr;
  }

  memcpy((uint8_t*)p + fp, d.data() + off + fp,
         filesize - fp); // the last partial page: the zeros after it stay
  return (uint8_t*)p;
}

bool Memory::mapFile(uint64_t addr, uint64_t size, int prot, const Bytes& d, uint64_t off,
                     uint64_t filesize, bool guest_writes) {
  if (!map(addr, size, prot)) {
    return false;
  }

  return !filesize || write(addr, d.data() + off, filesize);
}

bool Memory::discard(uint64_t addr, uint64_t size) {
  static const uint8_t zeros[65536] = {};

  for (uint64_t done = 0; done < size;) {
    size_t n = (size_t)std::min<uint64_t>(sizeof zeros, size - done);

    if (!write(addr + done, zeros, n)) {
      return false;
    }

    done += n;
  }

  return true;
}
