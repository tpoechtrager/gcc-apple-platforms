#include "macho/loader.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <functional>

// ---- fixups ----
uint64_t DynLoader::segAddr(Image* img, uint64_t segi, uint64_t off, int size) {
  if (segi >= img->segs.size() || off > img->segs[segi].vmsize ||
      (uint64_t)size > img->segs[segi].vmsize - off) {
    throw Fail(EXIT_BAD_IMAGE,
               fmt("%s: fixup at offset 0x%llx of segment %llu is outside the segment",
                   img->path.c_str(), (unsigned long long)off, (unsigned long long)segi));
  }

  return img->segs[segi].vmaddr + img->slide + off;
}

void DynLoader::fix(Image* img) {
  if (img->hasChained) {
    chainedFixups(img);
  } else if (img->has_info) {
    classicFixups(img);
  }
}

// N bytes at ADDR (a pointer into the memory of the guest when there is one).
uint64_t DynLoader::rd(Image*, uint64_t addr, int n) {
  if (uint8_t* p = mem.hostPtr(addr, n, false)) {
    uint64_t v = 0;
    memcpy(&v, p, n);
    return v;
  }

  return mem.readWord(addr, n);
}

void DynLoader::wr(Image*, uint64_t addr, uint64_t v, int n) {
  if (uint8_t* p = mem.hostPtr(addr, n, true)) {
    memcpy(p, &v, n);
    return;
  }

  mem.writeWord(addr, v, n);
}

void DynLoader::undefined(Image* img, const std::vector<std::string>& missing) {
  std::string names;

  for (auto& m : missing) {
    names += (names.empty() ? "" : " ") + m;
  }

  bool many = missing.size() > 1;
  throw Fail(EXIT_BAD_IMAGE, img->path + ": undefined symbol" + (many ? "s " : " ") + names +
                                 " (the small C library of the emulator does not have " +
                                 (many ? "them" : "it") + ")");
}

// The page_start entries of dyld_chained_starts_in_segment: a page without chain, a page whose entry
// indexes a list of starts in the same array (MultipleChains), and the mark of the last entry of such a list.
enum ChainedPageStart { NoChain = 0xffff, MultipleChains = 0x8000, LastChain = 0x8000 };

enum BindSymbolFlag { WeakImport = 1, NonWeakDefinition = 8 };

constexpr uint32_t MH_WEAK_DEFINES = 0x8000;

enum ImportFormat { PlainImport = 1, ImportAddend = 2, ImportAddend64 = 3 };

// Pointer32 is DYLD_CHAINED_PTR_32, the format of arm64_32 and other 32-bit images.
enum PointerFormat { Pointer64 = 2, Pointer32 = 3, Pointer64Offset = 6 };

void DynLoader::chainedFixups(Image* img) {
  const Bytes& d = img->d;
  uint64_t off = img->chained[0];
  const std::string& path = img->path;
  uint32_t version = get<uint32_t>(d, off), starts_off = get<uint32_t>(d, off + 4),
           imports_off = get<uint32_t>(d, off + 8), symbols_off = get<uint32_t>(d, off + 12),
           imports_count = get<uint32_t>(d, off + 16), imports_format = get<uint32_t>(d, off + 20),
           symbols_format = get<uint32_t>(d, off + 24);
  if (version != 0 || symbols_format != 0) {
    throw Fail(EXIT_BAD_IMAGE, path + ": unsupported chained fixups header");
  }

  struct Target {
    bool none;
    uint64_t v;
    int64_t addend;
  };

  std::vector<Target> targets;
  targets.reserve(imports_count);
  std::vector<std::string> missing;

  for (uint32_t i = 0; i < imports_count; i++) {
    uint64_t noff;
    int64_t ordinal, addend = 0;
    bool weak;

    if (imports_format == PlainImport) {
      uint32_t v = get<uint32_t>(d, off + imports_off + 4ull * i);
      noff = v >> 9;
      ordinal = v & 0xff;
      weak = v >> 8 & 1;

      if (ordinal > 0xf0) {
        ordinal -= 256;
      }
    } else if (imports_format ==
               ImportAddend) { // dyld_chained_import_addend: the addend is an int32_t
      uint32_t v = get<uint32_t>(d, off + imports_off + 8ull * i);
      addend = get<int32_t>(d, off + imports_off + 8ull * i + 4);
      noff = v >> 9;
      ordinal = v & 0xff;
      weak = v >> 8 & 1;

      if (ordinal > 0xf0) {
        ordinal -= 256;
      }
    } else if (imports_format == ImportAddend64) {
      uint64_t v = get<uint64_t>(d, off + imports_off + 16ull * i);
      addend = (int64_t)get<uint64_t>(d, off + imports_off + 16ull * i + 8);
      noff = v >> 32;
      ordinal = v & 0xffff;
      weak = v >> 16 & 1;

      if (ordinal > 0xfff0) {
        ordinal -= 65536;
      }
    } else {
      throw Fail(EXIT_BAD_IMAGE,
                 fmt("%s: unsupported chained imports format %u", path.c_str(), imports_format));
    }

    std::string name = cstrAt(d, off + symbols_off + noff);
    uint64_t v;

    if (!lookup(img, ordinal, name, v)) {
      if (!(weak || missingDylib(img, ordinal))) {
        missing.push_back(name);
      }

      targets.push_back(Target{true, 0, 0}); // a missing weak import is 0, whatever the addend
    } else {
      targets.push_back(Target{false, v, addend});
    }
  }

  if (!missing.empty()) {
    undefined(img, missing);
  }

  uint64_t starts = off + starts_off;
  uint64_t base = img->base + img->slide;
  uint32_t seg_count = get<uint32_t>(d, starts);

  for (uint32_t si = 0; si < seg_count; si++) {
    uint32_t so = get<uint32_t>(d, starts + 4 + 4ull * si);

    if (!so) {
      continue;
    }

    uint16_t page_size = get<uint16_t>(d, starts + so + 4),
             fmtp = get<uint16_t>(d, starts + so + 6),
             page_count = get<uint16_t>(d, starts + so + 20);
    uint64_t seg_off = get<uint64_t>(d, starts + so + 8);

    if (fmtp != Pointer64 && fmtp != Pointer32 && fmtp != Pointer64Offset) {
      throw Fail(EXIT_BAD_IMAGE,
                 fmt("%s: unsupported chained pointer format %u", path.c_str(), fmtp));
    }

    // The entries are 4 bytes in the 32-bit format and 8 bytes in the 64-bit formats. Both link their
    // next entry in units of 4 bytes.
    uint64_t width = fmtp == Pointer32 ? 4 : 8;
    uint32_t max_valid = get<uint32_t>(d, starts + so + 16), starts_size = get<uint32_t>(d, starts + so);

    for (uint32_t pi = 0; pi < page_count; pi++) {
      uint16_t ps = get<uint16_t>(d, starts + so + 22 + 2ull * pi);

      if (ps == NoChain) {
        continue;
      }

      // One chain start, or the list that the entry indexes.
      std::vector<uint16_t> chain_starts;

      if (ps & MultipleChains) {
        for (uint32_t k = ps & ~MultipleChains;; k++) {
          if (22 + 2ull * k + 2 > starts_size) {
            throw Fail(EXIT_BAD_IMAGE, path + ": chained fixups: the list of chain starts is cut off");
          }

          uint16_t e = get<uint16_t>(d, starts + so + 22 + 2ull * k);

          chain_starts.push_back(e & ~LastChain);

          if (e & LastChain) {
            break;
          }
        }
      } else {
        chain_starts.push_back(ps);
      }

      // The chain stays in its page. Reading and writing through one pointer to the page saves the lookup of
      // the memory for every entry. A page that has no pointer takes the slow path (rd, wr).
      uint64_t page_addr = base + seg_off + (uint64_t)pi * page_size;
      uint64_t page_len = 0;

      if (si < img->segs.size() && (uint64_t)pi * page_size < img->segs[si].vmsize) {
        page_len = std::min<uint64_t>(page_size, img->segs[si].vmsize - (uint64_t)pi * page_size);
      }

      uint8_t* page = page_len ? mem.hostPtr(page_addr, page_len, true) : nullptr;

      for (uint16_t cs : chain_starts) {
        uint64_t addr = page_addr + cs;

        for (;;) {
          uint64_t rel = addr - img->slide - (si < img->segs.size() ? img->segs[si].vmaddr : 0);

          if (si >= img->segs.size() || rel > img->segs[si].vmsize - width ||
              img->segs[si].vmsize < width) {
            throw Fail(EXIT_BAD_IMAGE,
                       fmt("%s: chained fixup at 0x%llx is outside segment %u", path.c_str(),
                           (unsigned long long)(addr - img->slide), si));
          }

          uint64_t in_page = addr - page_addr;
          uint8_t* slot = page && in_page <= page_len && width <= page_len - in_page ? page + in_page : nullptr;
          uint64_t raw = 0;

          if (slot) {
            memcpy(&raw, slot, width);
          } else {
            raw = rd(img, addr, width);
          }

          uint64_t nxt = fmtp == Pointer32 ? (raw >> 26) & 0x1f : (raw >> 51) & 0xfff, val;
          bool bind = fmtp == Pointer32 ? raw >> 31 : raw >> 63;

          if (bind) {
            uint64_t ordinal = fmtp == Pointer32 ? raw & 0xfffff : raw & 0xffffff,
                     inline_addend = fmtp == Pointer32 ? (raw >> 20) & 0x3f : (raw >> 24) & 0xff;

            if (ordinal >= targets.size()) {
              throw Fail(EXIT_BAD_IMAGE,
                         fmt("%s: chained bind to import %llu, but there are %zu imports",
                             path.c_str(), (unsigned long long)ordinal, targets.size()));
            }

            const Target& t = targets[ordinal];
            val = t.none ? 0 : t.v + (uint64_t)t.addend + inline_addend;
          } else if (fmtp == Pointer32) {
            uint32_t target = raw & 0x3ffffff;

            // A target above max_valid is not an address: dyld stores target - (0x04000000 +
            // max_valid) / 2 (a small integer in a pointer slot), unrelocated.
            val = target > max_valid ? (uint32_t)(target - (0x04000000u + max_valid) / 2)
                                     : target + img->slide;
          } else {
            uint64_t target = raw & 0xfffffffffull, high8 = (raw >> 36) & 0xff;
            val = (target + (fmtp == Pointer64Offset ? base : img->slide)) | (high8 << 56);
          }

          if (slot) {
            memcpy(slot, &val, width);
          } else {
            wr(img, addr, val, width);
          }

          if (nxt == 0) {
            break;
          }

          addr += nxt * 4;
        }
      }
    }
  }
}

// The binds of an opcode stream of LC_DYLD_INFO (bind, lazy bind, weak bind): segment index, offset
// in the segment, symbol, dylib ordinal, addend, symbol flags, type.
typedef std::function<void(uint64_t segi, uint64_t off, const std::string& name, int64_t ordinal,
                           int64_t addend, int flags, int typ)>
    BindFn;

// The high nibble selects the operation. The low nibble carries its immediate operand.
enum class BindMode { Regular, Lazy, Weak };
enum class BindOpcode : uint8_t {
  Done = 0x00,
  SetOrdinal = 0x10,
  SetOrdinalUleb = 0x20,
  SetSpecialOrdinal = 0x30,
  SetSymbol = 0x40,
  SetType = 0x50,
  SetAddend = 0x60,
  SetSegmentOffset = 0x70,
  AddAddress = 0x80,
  Bind = 0x90,
  BindAddAddress = 0xa0,
  BindAddScaled = 0xb0,
  BindSkipping = 0xc0,
};

static void walkBinds(Image* img, uint64_t off, uint64_t size, BindMode mode, const BindFn& fn) {
  const Bytes& d = img->d;
  uint64_t i = off, end = off + size;
  uint64_t w = img->w, a = 0, segi = 0;
  std::string name;
  int flags = 0, typ = PointerFixup;
  int64_t addend = 0, ordinal = 0;

  while (i < end) {
    uint8_t b = get<uint8_t>(d, i++);
    const auto op = static_cast<BindOpcode>(b & 0xf0);
    const int imm = b & 0x0f;

    switch (op) {
      case BindOpcode::Done: // DONE ends the entry of a lazy bind and the whole stream of the
                             // others
        if (mode != BindMode::Lazy) {
          return;
        }

        addend = 0;
        typ = PointerFixup;
        break;

      case BindOpcode::SetOrdinal:
        ordinal = imm;
        break;

      case BindOpcode::SetOrdinalUleb:
        ordinal = (int64_t)uleb(d, i);
        break;

      case BindOpcode::SetSpecialOrdinal:
        ordinal = imm ? (int64_t)(imm | 0xf0) - 256 : 0;
        break;

      case BindOpcode::SetSymbol:
        name = cstrAt(d, i);
        i += name.size() + 1;
        flags = imm;
        break;

      case BindOpcode::SetType:
        typ = imm;
        break;

      case BindOpcode::SetAddend:
        addend = sleb(d, i);
        break;

      case BindOpcode::SetSegmentOffset:
        segi = imm;
        a = uleb(d, i);
        break;

      case BindOpcode::AddAddress:
        a += uleb(d, i);
        break;

      case BindOpcode::Bind:
      case BindOpcode::BindAddAddress:
      case BindOpcode::BindAddScaled:
      case BindOpcode::BindSkipping: {
        uint64_t times = 1, skip = 0;

        if (op == BindOpcode::BindSkipping) {
          times = uleb(d, i);
          skip = uleb(d, i);
        }

        for (uint64_t t = 0; t < times; t++) {
          if (!(mode == BindMode::Weak && (flags & NonWeakDefinition))) {
            fn(segi, a, name, ordinal, addend, flags, typ); // 8: a definition of the image itself
          }

          a += w + skip;
        }

        if (op == BindOpcode::BindAddAddress) {
          a += uleb(d, i);
        } else if (op == BindOpcode::BindAddScaled) {
          a += imm * w;
        }

        break;
      }

      default:
        throw Fail(EXIT_BAD_IMAGE, fmt("%s: unknown bind opcode 0x%x", img->path.c_str(), b));
    }
  }
}

void DynLoader::classicFixups(Image* img) {
  const uint32_t* info = img->info;
  uint64_t mask = img->w == 8 ? ~0ull : 0xffffffffull;

  if (img->slide && info[1]) {
    rebase(img, info[0], info[1]);
  }

  std::vector<std::string> missing;
  std::unordered_set<std::string> seen_missing;

  struct BindStream {
    uint32_t off, size;
    BindMode mode;
  };

  for (BindStream m : {BindStream{info[2], info[3], BindMode::Regular},
                       BindStream{info[6], info[7], BindMode::Lazy},
                       BindStream{info[4], info[5], BindMode::Weak}}) {
    if (!m.size) {
      continue;
    }

    // Only images marked MH_WEAK_DEFINES participate in weak coalescing.
    if (m.mode == BindMode::Weak) {
      bool others = false;

      for (Image* o : images) {
        if (o->flags & MH_WEAK_DEFINES) {
          others = true;
        }
      }

      if (!others) {
        continue;
      }
    }

    walkBinds(img, m.off, m.size, m.mode,
              [&](uint64_t segi, uint64_t o, const std::string& name, int64_t ordinal,
                  int64_t addend, int flags, int typ) {
                if (m.mode == BindMode::Weak) {
                  ordinal = SpecialOrdinal::WeakLookup;
                }

                if (typ != PointerFixup) {
                  throw Fail(EXIT_BAD_IMAGE,
                             fmt("%s: unsupported bind type %d", img->path.c_str(), typ));
                }

                uint64_t v;
                if (!lookup(img, ordinal, name, v)) {
                  // A weak bind without a definition elsewhere keeps the image's own pointer. A
                  // missing weak import (or an import from a missing weak dylib) is 0, whatever the
                  // addend.
                  if (m.mode == BindMode::Weak) {
                    return;
                  }

                  if (!((flags & WeakImport) || missingDylib(img, ordinal)) &&
                      seen_missing.insert(name).second) {
                    missing.push_back(name);
                  }

                  v = 0;
                  addend = 0;
                }

                uint64_t val = (v + (uint64_t)addend) & mask;
                wr(img, segAddr(img, segi, o, img->w), val, img->w);
              });
  }

  if (!missing.empty()) {
    undefined(img, missing);
  }
}

// Slide the pointers of the rebase opcodes of LC_DYLD_INFO.
