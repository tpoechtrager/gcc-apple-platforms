#include "core/machine.h"

// Mach VM calls return kern_return_t directly, unlike mmap.
enum KernelResult { Success = 0, NoSpace = 3, InvalidArgument = 4 };

void Syscalls::memoryCall(uint64_t num, uint64_t r0, uint64_t r1, uint64_t r2) {
  Memory& m = machine.mem();
  uint64_t page = machine.arch().page;
  int ws = machine.arch().ws;

  switch (num) {
    case guest::Call::Mmap:    // mmap(addr, len, prot, flags, fd, off): anonymous only
    case guest::Call::MmapLow: { // the same below 4 GB (64-bit guests: thread stacks)
      if (!mapsReady) {
        lowMap.init(HEAP_BASE, HEAP_LIMIT);
        highMap.init(HEAP64_BASE, HEAP64_LIMIT);
        mapsReady = true;
      }

      uint64_t size = roundup(r1, page), addr;
      AddrRanges& r = machine.arch().wide && num == guest::Call::Mmap ? highMap : lowMap;

      if (size == 0 || size < r1 || !r.alloc(size, page, &addr)) {
        machine.setRet(-1);
        return;
      }

      if (!m.map(addr, size, MEM_R | MEM_W)) { // the host has no memory for it
        r.cancel(addr, size, page);
        machine.setRet(-1);
        return;
      }

      machine.setRet(addr);
      return;
    }

    case guest::Call::Munmap: { // munmap(addr, len): what is not mapped is skipped
      uint64_t size = roundup(r1, page);

      if (r0 % page || size == 0 || r0 + size < r0) {
        machine.setRet(-1);
        return;
      }

      auto unmap = [&](uint64_t a, uint64_t n) { m.unmap(a, n); };

      if (mapsReady) {
        lowMap.release(r0, r0 + size, page, unmap);
        highMap.release(r0, r0 + size, page, unmap);
      }

      machine.setRet(0);
      return;
    }

    case guest::Call::Madvise: { // madvise(addr, len, advice): the pages of anonymous memory that the program does not
                                 // need are freed; the other advice is ignored
      enum { DarwinDontneed = 4, DarwinFree = 5, DarwinFreeReusable = 7 }; // the numbers of Darwin
      uint64_t size = roundup(r1, page);

      if (r0 % page || size < r1 || r0 + size < r0) {
        machine.setRet(-1);
        return;
      }

      if (size && (r2 == DarwinDontneed || r2 == DarwinFree || r2 == DarwinFreeReusable) &&
          !m.discard(r0, size)) {
        machine.setRet(-1);
        return;
      }

      machine.setRet(0);
      return;
    }

    case guest::Call::VmAllocate: { // vm_allocate(&addr, size): anywhere, the address is returned
                                    // in *addr
      uint64_t size = roundup(r1, page), pg = VM_BASE / page, n = size / page;

      while (pg + n <= VM_LIMIT / page) {
        uint64_t busy = 0;
        bool any = false;

        for (uint64_t p = pg; p < pg + n; p++) {
          if (vmPages.count(p)) {
            busy = p;
            any = true;
          }
        }

        if (!any) {
          break;
        }

        pg = busy + 1;
      }

      if (size == 0 || pg + n > VM_LIMIT / page) {
        machine.setRet(NoSpace);
        return;
      } // KERN_NO_SPACE

      m.mmapOrDie(pg * page, size, MEM_R | MEM_W);

      for (uint64_t p = pg; p < pg + n; p++) {
        vmPages.insert(p);
      }

      m.writeWord(r0, pg * page, ws);
      machine.setRet(Success);
      return;
    }

    case guest::Call::VmDeallocate: // vm_deallocate(addr, size): pages that are not mapped are
                                    // skipped
      for (uint64_t p = r0 / page; p < roundup(r0 + r1, page) / page; p++) {
        if (vmPages.count(p)) {
          m.unmap(p * page, page);
          vmPages.erase(p);
        }
      }

      machine.setRet(Success);
      return;
    case guest::Call::VmRemap: { // vm_remap(block): block = target, size, src, flags; returns cur
                                 // and max after
                                 // them
      uint64_t target = m.readWord(r0, ws), size = m.readWord(r0 + ws, ws),
               src = m.readWord(r0 + 2 * ws, ws), flags = m.readWord(r0 + 3 * ws, ws);
      uint64_t lo = target / page, hi = roundup(target + size, page) / page;

      if (flags != 0 || target % page || src % page || size % page) {
        machine.setRet(InvalidArgument);
        return;
      } // KERN_INVALID_ARGUMENT: only a fixed address

      bool bad = false;

      for (uint64_t p = lo; p < hi; p++) {
        if (vmPages.count(p) || p * page < VM_BASE || p * page >= VM_LIMIT) {
          bad = true;
        }
      }

      if (bad) {
        machine.setRet(NoSpace);
        return;
      } // KERN_NO_SPACE: the target must be a free hole

      Bytes data = m.readBytes(src, size); // a copy: the emulator cannot share pages
      m.mmapOrDie(target, size, MEM_R | MEM_X);
      m.mustWrite(target, data.data(), data.size());

      for (uint64_t p = lo; p < hi; p++) {
        vmPages.insert(p);
      }

      m.writeWord(r0 + 4 * ws, MEM_R | MEM_X, ws);
      m.writeWord(r0 + 5 * ws, MEM_ALL, ws);
      machine.setRet(Success);
      return;
    }
  }

  throw Fail(EXIT_BAD_SYSCALL, fmt("unknown system call %llu at %s", (unsigned long long)num,
                                   machine.where().c_str()));
}
