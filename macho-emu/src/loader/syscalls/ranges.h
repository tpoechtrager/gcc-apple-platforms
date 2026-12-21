// The address ranges of mmap: a first-fit allocator over [lo, hi) with a list of the free ranges that
// merges neighbours, and the list of the blocks in use (what the program has mapped).
#pragma once
#include <cstdint>
#include <map>

class AddrRanges {
public:
  void init(uint64_t lo, uint64_t hi) {
    free_.clear();
    used_.clear();
    free_[lo] = hi;
  }

  // The lowest range of SIZE bytes (a multiple of PAGE) that fits, followed by one page that
  // stays unmapped, or false. The block in use is [*addr, *addr + size).
  bool alloc(uint64_t size, uint64_t page, uint64_t* addr) {
    for (auto it = free_.begin(); it != free_.end(); ++it) {
      if (it->second - it->first < size + page) {
        continue;
      }

      uint64_t a = it->first, e = it->second;
      free_.erase(it);

      if (a + size + page < e) {
        free_[a + size + page] = e;
      }

      used_[a] = a + size;
      *addr = a;
      return true;
    }

    return false;
  }

  // Give back a block that alloc returned and was not used, with its guard page.
  void cancel(uint64_t addr, uint64_t size, uint64_t page) {
    used_.erase(addr);
    put(addr, addr + size + page);
  }

  // Remove [a, e) from the blocks in use and call UNMAP for each part that was in use. The
  // guard page after the end of a block goes back with its last part.
  template <class F>
  void release(uint64_t a, uint64_t e, uint64_t page, F unmap) {
    auto it = used_.upper_bound(a);

    if (it != used_.begin()) {
      --it;
    }

    while (it != used_.end() && it->first < e) {
      uint64_t s = it->first, t = it->second;

      if (t <= a) {
        ++it;
        continue;
      }

      uint64_t cs = a > s ? a : s, ce = e < t ? e : t;
      it = used_.erase(it);

      if (s < cs) {
        used_[s] = cs;
      }

      if (ce < t) {
        used_[ce] = t;
      }

      unmap(cs, ce - cs);
      put(cs, ce == t ? ce + page : ce);
    }
  }

private:
  void put(uint64_t s, uint64_t e) {
    auto n = free_.lower_bound(s);

    if (n != free_.end() && n->first == e) {
      e = n->second;
      n = free_.erase(n);
    }

    if (n != free_.begin()) {
      auto p = std::prev(n);

      if (p->second == s) {
        s = p->first;
        free_.erase(p);
      }
    }

    free_[s] = e;
  }

  std::map<uint64_t, uint64_t> free_; // start -> end
  std::map<uint64_t, uint64_t> used_; // start -> end of the blocks in use
};
