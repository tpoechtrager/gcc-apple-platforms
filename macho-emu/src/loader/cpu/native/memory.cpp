#ifndef __APPLE__
#include "native.h"
#include <fcntl.h>
#include <sys/mman.h>

#ifdef MAP_POPULATE
#define POPULATE MAP_POPULATE
#else
#define POPULATE 0
#endif

namespace native {
bool NativeCpu::map(uint64_t addr, uint64_t size, int prot) {
  return mapInit(addr, size, prot, nullptr, 0);
}

// map, with INITLEN bytes at INIT as the contents. The kernel copies them into the pages of the memfd (pwrite) and
// the mmap maps the pages that exist in one call. Writing through the mapping takes a page fault for every page.
bool NativeCpu::mapInit(uint64_t addr, uint64_t size, int prot, const uint8_t* init, uint64_t initlen) {
  uint64_t end = addr + size;

  if (addr % PAGE || size % PAGE || size == 0 || end < addr || end > (1ull << 47)) {
    return false;
  }

  if (addr < area.hi && end > area.lo) {
    return false;
  }

  auto it = regions.lower_bound(addr);
  if (it != regions.end() && it->first < end) {
    return false;
  }

  if (it != regions.begin() && std::prev(it)->second.end > addr) {
    return false;
  }

  int fd = memfd_create("macho-emu-guest", MFD_CLOEXEC);
  if (fd < 0) {
    return false;
  }

  void* p = MAP_FAILED;
  bool ok = ftruncate(fd, (off_t)size) == 0;

  for (uint64_t done = 0; ok && done < initlen;) {
    ssize_t k = pwrite(fd, init + done, initlen - done, (off_t)done);

    ok = k > 0;
    done += ok ? (uint64_t)k : 0;
  }

  if (ok) {
    p = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED | (initlen ? POPULATE : 0), fd, 0);
  }

  if (p == MAP_FAILED) {
    close(fd);
    return false;
  }

  Region r;
  r.start = addr;
  r.end = end;
  r.prot = prot;
  r.local = (uint8_t*)p;
  r.view = std::make_shared<uint64_t>(size);
  regions[addr] = r;
  if (initlen && (prot & MEM_X)) {
    flush((uint8_t*)p, initlen);
  }

  ops.push_back({MappingOp::MapShared, addr, size, (uint64_t)prot, fd, true});
  return true;
}

bool NativeCpu::protect(uint64_t addr, uint64_t size, int prot) {
  if (!covered(addr, size)) {
    return false;
  }

  if (prot & MEM_W) {
    promote(addr, size); // a page that the program can write must be seen by this process too
  }

  split(addr);
  split(addr + size);

  for (auto it = regions.find(addr); it != regions.end() && it->first < addr + size; ++it) {
    it->second.prot = prot;

    if (prot & MEM_X) {
      flush(it->second.local, it->second.end - it->second.start);
    }
  }

  ops.push_back({MappingOp::Protect, addr, size, (uint64_t)prot, -1, false});
  return true;
}

bool NativeCpu::unmap(uint64_t addr, uint64_t size) {
  if (size == 0) {
    return true;
  }

  uint64_t end = addr + size;
  split(addr);
  split(end);
  forgetFileback(addr, end);

  for (auto it = regions.lower_bound(addr); it != regions.end() && it->first < end;) {
    release(it->second);
    it = regions.erase(it);
  }

  ops.push_back({MappingOp::Unmap, addr, size, 0, -1, false});
  return true;
}

bool NativeCpu::mapFile(uint64_t addr, uint64_t size, int prot, const Bytes& d, uint64_t off,
                        uint64_t filesize, bool guest_writes) {
  uint64_t fp = filesize & ~(PAGE - 1);

  if (guest_writes && filesize) {
    return mapInit(addr, size, prot, d.data() + off, filesize);
  }

  if (guest_writes || !fp || size % PAGE || addr % PAGE || (d.fileOff() + off) % PAGE) {
    return Memory::mapFile(addr, size, prot, d, off, filesize, guest_writes);
  }

  uint64_t end = addr + size;
  if (addr < area.hi && end > area.lo) {
    return false;
  }

  auto it = regions.lower_bound(addr);
  if (it != regions.end() && it->first < end) {
    return false;
  }

  if (it != regions.begin() && std::prev(it)->second.end > addr) {
    return false;
  }

  uint8_t* p = hostBlock(d, off, fp, size); // only the whole pages of the file
  int ffd = p ? fcntl(d.fd(), F_DUPFD_CLOEXEC, 3)
              : -1; // our own: the image may be gone before the helper runs
  if (ffd < 0) {
    if (p) {
      munmap(p, size);
    }

    p = nullptr;
  }

  if (!p) {
    return Memory::mapFile(addr, size, prot, d, off, filesize, guest_writes);
  }

  if (size > fp) { // the partial page and the zeros: a memfd
    int fd = memfd_create("macho-emu-guest", MFD_CLOEXEC);
    void* q = MAP_FAILED;

    if (fd >= 0 && ftruncate(fd, (off_t)(size - fp)) == 0) {
      q = mmap(p + fp, size - fp, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    }

    if (q == MAP_FAILED) {
      if (fd >= 0) {
        close(fd);
      }

      close(ffd);
      munmap(p, size);
      return false;
    }

    memcpy(p + fp, d.data() + off + fp, filesize - fp);
    ops.push_back({MappingOp::MapPrivate, addr, fp,
                   (uint64_t)prot | (d.fileOff() + off) / PAGE << 8, ffd, true});
    ops.push_back({MappingOp::MapShared, addr + fp, size - fp, (uint64_t)prot, fd, true});
  } else {
    ops.push_back({MappingOp::MapPrivate, addr, fp,
                   (uint64_t)prot | (d.fileOff() + off) / PAGE << 8, ffd, true});
  }

  Region r;
  r.start = addr;
  r.end = end;
  r.prot = prot;
  r.local = p;
  r.view = std::make_shared<uint64_t>(size);
  regions[addr] = r;
  fileback[addr] = addr + fp;
  return true;
}

bool NativeCpu::discard(uint64_t addr, uint64_t size) {
  if (!covered(addr, size)) {
    return false;
  }

  promote(addr, size); // a page that is still the file of the program is copied first, then freed like the others

  // The mapping of this process and the one of the helper share the pages of one memfd: freeing them here
  // makes both read zeros.
  for (uint64_t a = addr, end = addr + size; a < end;) {
    Region* r = find(a);
    uint64_t k = std::min(end, r->end) - a;

    if (madvise(r->local + (a - r->start), k, MADV_REMOVE) != 0) {
      memset(r->local + (a - r->start), 0, k);
    }

    a += k;
  }

  return true;
}

uint8_t* NativeCpu::hostPtr(uint64_t addr, size_t n, bool write) {
  Region* r = find(addr);

  if (!r || addr + n < addr || addr + n > r->end) {
    return nullptr;
  }

  if (write) {
    promote(addr, n);
  }

  return r->local + (addr - r->start);
}

bool NativeCpu::read(uint64_t addr, void* buf, size_t n) {
  if (!covered(addr, n)) {
    return false;
  }

  uint8_t* out = (uint8_t*)buf;

  while (n) {
    Region* r = find(addr);
    size_t k = (size_t)std::min<uint64_t>(n, r->end - addr);
    memcpy(out, r->local + (addr - r->start), k);
    out += k;
    addr += k;
    n -= k;
  }

  return true;
}

bool NativeCpu::write(uint64_t addr, const void* buf, size_t n) {
  if (!covered(addr, n)) {
    return false;
  }

  promote(addr, n);
  const uint8_t* in = (const uint8_t*)buf;

  while (n) {
    Region* r = find(addr);
    size_t k = (size_t)std::min<uint64_t>(n, r->end - addr);
    uint8_t* p = r->local + (addr - r->start);
    memcpy(p, in, k);

    if (r->prot & MEM_X) {
      flush(p, k);
    }

    in += k;
    addr += k;
    n -= k;
  }

  return true;
}

NativeCpu::Region* NativeCpu::find(uint64_t addr) {
  auto it = regions.upper_bound(addr);

  if (it == regions.begin()) {
    return nullptr;
  }

  --it;
  return addr < it->second.end ? &it->second : nullptr;
}

bool NativeCpu::covered(uint64_t addr, uint64_t size) {
  uint64_t end = addr + size;

  if (end < addr) {
    return false;
  }
  while (addr < end) {
    Region* r = find(addr);

    if (!r) {
      return false;
    }

    addr = r->end;
  }

  return true;
}

void NativeCpu::split(uint64_t at) {
  Region* r = find(at);

  if (r && r->start < at) {
    Region n = *r;
    n.start = at;
    n.local = r->local + (at - r->start);
    r->end = at;
    regions[at] = n;
  }
}

void NativeCpu::release(Region& r) {
  uint64_t n = r.end - r.start;
  *r.view -= n;
  if (*r.view > 0) {
    madvise(r.local, n, MADV_REMOVE); // the rest of the mapping stays, this part is freed
  }

  munmap(r.local, n);
}

void NativeCpu::forgetFileback(uint64_t a, uint64_t e) {
  std::vector<std::pair<uint64_t, uint64_t>> hit;
  auto it = fileback.upper_bound(a);

  if (it != fileback.begin()) {
    --it;
  }

  for (; it != fileback.end() && it->first < e;) {
    if (it->second > a) {
      hit.push_back(*it);
      it = fileback.erase(it);
    } else {
      ++it;
    }
  }

  for (auto& h : hit) {
    if (h.first < a) {
      fileback[h.first] = a;
    }

    if (h.second > e) {
      fileback[e] = h.second;
    }
  }
}

void NativeCpu::promote(uint64_t addr, uint64_t n) {
  if (fileback.empty() || !n) {
    return;
  }

  uint64_t a = addr & ~(PAGE - 1), e = (addr + n + PAGE - 1) & ~(PAGE - 1);
  std::vector<std::pair<uint64_t, uint64_t>> hits;
  auto it = fileback.upper_bound(a);

  if (it != fileback.begin()) {
    --it;
  }

  for (; it != fileback.end() && it->first < e; ++it) {
    if (it->second > a) {
      hits.push_back({std::max(it->first, a), std::min(it->second, e)});
    }
  }

  for (auto& h : hits) {
    forgetFileback(h.first, h.second);

    for (uint64_t p = h.first; p < h.second;) {
      Region* r = find(p);
      uint64_t k = std::min(h.second, r->end) - p;
      uint8_t* host = r->local + (p - r->start);
      int fd = memfd_create("macho-emu-guest", MFD_CLOEXEC);
      void* t = MAP_FAILED;

      if (fd >= 0 && ftruncate(fd, (off_t)k) == 0) {
        t = mmap(nullptr, k, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
      }

      if (t == MAP_FAILED) {
        throw Fail(EXIT_INTERNAL, "cannot copy a file page of the program");
      }

      memcpy(t, host, k);
      munmap(t, k);

      if (mmap(host, k, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) == MAP_FAILED) {
        throw Fail(EXIT_INTERNAL, "cannot copy a file page of the program");
      }

      ops.push_back({MappingOp::MapShared, p, k, (uint64_t)r->prot, fd, true});
      p += k;
    }
  }
}
} // namespace native
#endif
