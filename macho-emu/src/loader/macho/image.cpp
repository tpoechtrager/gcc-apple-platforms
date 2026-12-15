#include "image.h"

Image::Image(const std::string& p, Bytes data, bool wide_)
    : path(p), d(std::move(data)), wide(wide_) {
  if (d.size() < 32) {
    throw Fail(EXIT_BAD_IMAGE, path + ": too short for a Mach-O file");
  }

  w = wide ? 8 : 4;
  uint32_t magic = get<uint32_t>(d, 0), sub_ = get<uint32_t>(d, 8);
  cpu = get<uint32_t>(d, 4);
  ftype = get<uint32_t>(d, 12);
  flags = get<uint32_t>(d, 24);
  sub = sub_ & 0xffffff;

  if (magic != (wide ? MH_MAGIC_64 : MH_MAGIC)) {
    throw Fail(EXIT_BAD_IMAGE, path + ": not a Mach-O file of this architecture");
  }

  if (sub == CPU_SUBTYPE_ARM64E && wide && cpu == CPU_TYPE_ARM64) {
    throw Fail(EXIT_BAD_IMAGE, path + ": arm64e images are not supported (pointer authentication)");
  }

  thumb = cpu == CPU_TYPE_ARM;
  bool have_base = false;
  LoadCommands commands(d, wide ? 32 : 28);
  uint32_t cmd;
  uint64_t o;

  while (commands.next(cmd, o)) {
    if (cmd == (wide ? LC_SEGMENT_64 : LC_SEGMENT)) {
      SegCmd s;

      if (o + 24 > d.size()) {
        throw Fail(EXIT_BAD_IMAGE, "truncated Mach-O file");
      }

      s.name =
          std::string((const char*)d.data() + o + 8, strnlen((const char*)d.data() + o + 8, 16));
      if (wide) {
        s.vmaddr = get<uint64_t>(d, o + 24);
        s.vmsize = get<uint64_t>(d, o + 32);
        s.fileoff = get<uint64_t>(d, o + 40);
        s.filesize = get<uint64_t>(d, o + 48);
        s.initprot = get<int32_t>(d, o + 60);
      } else {
        s.vmaddr = get<uint32_t>(d, o + 24);
        s.vmsize = get<uint32_t>(d, o + 28);
        s.fileoff = get<uint32_t>(d, o + 32);
        s.filesize = get<uint32_t>(d, o + 36);
        s.initprot = get<uint32_t>(d, o + 44);
      }

      segs.push_back(s);
      if (s.name == "__TEXT") {
        base = s.vmaddr;
        have_base = true;
      }
    } else if (cmd == LC_MAIN) {
      entryoff = get<uint64_t>(d, o + 8);
      has_entryoff = true;
    } else if (cmd == LC_UNIXTHREAD) {
      unixthread = true; // programs for iOS before 6.0 start in crt1.o of the SDK; the loader
                         // starts main itself
    } else if (cmd == LC_DYLD_INFO || cmd == LC_DYLD_INFO_ONLY) {
      for (int k = 0; k < 10; k++) {
        info[k] = get<uint32_t>(d, o + 8 + 4 * k);
      }

      has_info = true;
      trie[0] = info[8];
      trie[1] = info[9];
    } else if (cmd == LC_DYLD_EXPORTS_TRIE) {
      trie[0] = get<uint32_t>(d, o + 8);
      trie[1] = get<uint32_t>(d, o + 12);
    } else if (cmd == LC_DYLD_CHAINED_FIXUPS) {
      chained[0] = get<uint32_t>(d, o + 8);
      chained[1] = get<uint32_t>(d, o + 12);
      hasChained = true;
    } else if (cmd == LC_SYMTAB) {
      for (int k = 0; k < 4; k++) {
        symtab[k] = get<uint32_t>(d, o + 8 + 4 * k);
      }

      has_symtab = true;
    } else if (cmd == LC_LOAD_DYLIB || cmd == LC_LOAD_WEAK_DYLIB || cmd == LC_REEXPORT_DYLIB ||
               cmd == LC_LOAD_UPWARD_DYLIB || cmd == LC_ID_DYLIB) {
      uint32_t nameoff = get<uint32_t>(d, o + 8);
      std::string name = cstrAt(d, o + nameoff);

      if (cmd == LC_ID_DYLIB) {
        install = name;
      } else {
        deps.push_back(Dep{name, cmd == LC_LOAD_DYLIB        ? DEP_LOAD
                                 : cmd == LC_LOAD_WEAK_DYLIB ? DEP_WEAK
                                 : cmd == LC_REEXPORT_DYLIB  ? DEP_REEXPORT
                                                             : DEP_UPWARD});
      }
    } else if (cmd == LC_RPATH) {
      rpaths.push_back(cstrAt(d, o + get<uint32_t>(d, o + 8)));
    } else if (isDylibHarmlessCmd(cmd) || cmd == LC_LOAD_DYLINKER) {
    } else {
      throw unsupportedCmd(path, cmd);
    }
  }

  if (!have_base) {
    throw Fail(EXIT_BAD_IMAGE, path + ": no __TEXT segment");
  }
}

// One node of the export trie at NODE, NAME matched up to POS. The edges of a trie need not be
// disjoint (two children may start with the same letters), so every matching edge is tried.
bool Image::trieFind(uint64_t node, size_t pos, const std::string& name, uint64_t& addr, bool& weak,
                     int depth) {
  uint64_t lo = trie[0], hi = (uint64_t)trie[0] + trie[1];

  if (depth > 4096 || node >= hi) {
    return false;
  }

  uint64_t i = node;
  uint64_t tsize = uleb(d, i);

  if (pos == name.size() && tsize) {
    uint64_t j = i;
    uint64_t flags = uleb(d, j);

    if (!(flags & 0x18) &&
        (flags & 3) != 2) { // not a re-export, a stub with a resolver or an absolute symbol
      addr = base + uleb(d, j) + slide;
      weak = (flags & 4) != 0;
      return true;
    }
  }

  if (i >= hi || tsize >= hi - i) {
    return false;
  }

  i += tsize;
  unsigned nchildren = get<uint8_t>(d, i++);

  const auto* data = d.data();
  const auto* cursor = data + i;
  const auto* end = data + hi;

  for (unsigned c = 0; c < nchildren; c++) {
    size_t matched = pos;
    while (cursor < end && *cursor && matched < name.size() &&
           *cursor == static_cast<uint8_t>(name[matched])) {
      ++cursor;
      ++matched;
    }

    bool matches = cursor < end && !*cursor;
    while (cursor < end && *cursor) {
      ++cursor;
    }

    if (cursor == end) {
      throw Fail(EXIT_BAD_IMAGE, path + ": unterminated export trie edge");
    }
    ++cursor;

    // Most siblings don't match. Skip their variable-length offsets without
    // decoding them on every symbol lookup.
    uint64_t offset = cursor - data;
    do {
      if (cursor == end) {
        throw Fail(EXIT_BAD_IMAGE, path + ": truncated export trie offset");
      }
    } while (*cursor++ & 0x80);

    if (!matches) {
      continue;
    }

    uint64_t child = uleb(d, offset);
    if (child < hi - lo && trieFind(lo + child, matched, name, addr, weak, depth + 1)) {
      return true;
    }
  }

  return false;
}

bool Image::findExport(const std::string& name, uint64_t& addr, bool& weak) {
  if (thumb || !trie[1] || haveExports) { // the map: 32-bit ARM, no trie, or built already
    const SymMap& ex = exports();
    auto it = ex.find(name);

    if (it == ex.end()) {
      return false;
    }

    addr = it->second;
    weak = isWeakDef(name);
    return true;
  }

  if ((uint64_t)trie[0] + trie[1] > d.size()) {
    throw Fail(EXIT_BAD_IMAGE, path + ": the export trie exceeds the file");
  }

  return trieFind(trie[0], 0, name, addr, weak, 0);
}

const SymMap& Image::exports() {
  if (haveExports) {
    return exports_;
  }

  haveExports = true;
  if (has_symtab) {
    uint32_t symoff = symtab[0], nsyms = symtab[1], stroff = symtab[2];
    uint64_t step = wide ? 16 : 12;
    exports_.reserve(nsyms / 2 + 16);

    for (uint32_t i = 0; i < nsyms; i++) {
      uint64_t s = symoff + step * i;

      if (get<uint8_t>(d, s + 4) != 0x0f) {
        continue; // N_SECT and N_EXT, not N_PEXT and not a debugging symbol
      }

      uint32_t strx = get<uint32_t>(d, s);
      uint16_t desc = get<uint16_t>(d, s + 6);
      uint64_t value = wide ? get<uint64_t>(d, s + 8) : get<uint32_t>(d, s + 8);
      std::string name = cstrAt(d, stroff + (uint64_t)strx);
      exports_[name] = (value + slide) | ((thumb && (desc & 8)) ? 1 : 0);

      if (desc & 0x80) {
        weakDefs.insert(name); // N_WEAK_DEF
      }
    }
  }

  return exports_;
}

uint64_t Image::segEnd() const {
  uint64_t e = 0;

  for (auto& s : segs) {
    if (s.name != "__PAGEZERO" && s.vmsize) {
      e = std::max(e, s.vmaddr + s.vmsize);
    }
  }

  return e;
}
