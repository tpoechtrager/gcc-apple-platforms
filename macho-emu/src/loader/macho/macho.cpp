#include <fcntl.h>
#include "macho/macho.h"
#include <cstdio>
#include <set>
#include <sys/stat.h>

std::string g_emu_dir;
std::string g_rt_dir;

static std::string lcName(uint32_t cmd) {
  static const std::unordered_map<uint32_t, const char*> names = {
      {LC_SEGMENT, "LC_SEGMENT"},
      {LC_SYMTAB, "LC_SYMTAB"},
      {LC_THREAD, "LC_THREAD"},
      {LC_UNIXTHREAD, "LC_UNIXTHREAD"},
      {LC_DYSYMTAB, "LC_DYSYMTAB"},
      {LC_LOAD_DYLIB, "LC_LOAD_DYLIB"},
      {LC_ID_DYLIB, "LC_ID_DYLIB"},
      {LC_LOAD_DYLINKER, "LC_LOAD_DYLINKER"},
      {LC_SEGMENT_64, "LC_SEGMENT_64"},
      {LC_UUID, "LC_UUID"},
      {LC_CODE_SIGNATURE, "LC_CODE_SIGNATURE"},
      {LC_SEGMENT_SPLIT_INFO, "LC_SEGMENT_SPLIT_INFO"},
      {LC_ENCRYPTION_INFO, "LC_ENCRYPTION_INFO"},
      {LC_DYLD_INFO, "LC_DYLD_INFO"},
      {LC_VERSION_MIN_MACOSX, "LC_VERSION_MIN_MACOSX"},
      {LC_VERSION_MIN_IPHONEOS, "LC_VERSION_MIN_IPHONEOS"},
      {LC_FUNCTION_STARTS, "LC_FUNCTION_STARTS"},
      {LC_DYLD_ENVIRONMENT, "LC_DYLD_ENVIRONMENT"},
      {LC_DATA_IN_CODE, "LC_DATA_IN_CODE"},
      {LC_SOURCE_VERSION, "LC_SOURCE_VERSION"},
      {LC_DYLIB_CODE_SIGN_DRS, "LC_DYLIB_CODE_SIGN_DRS"},
      {LC_ENCRYPTION_INFO_64, "LC_ENCRYPTION_INFO_64"},
      {LC_LINKER_OPTION, "LC_LINKER_OPTION"},
      {LC_LINKER_OPTIMIZATION_HINT, "LC_LINKER_OPTIMIZATION_HINT"},
      {LC_VERSION_MIN_TVOS, "LC_VERSION_MIN_TVOS"},
      {LC_VERSION_MIN_WATCHOS, "LC_VERSION_MIN_WATCHOS"},
      {LC_NOTE, "LC_NOTE"},
      {LC_BUILD_VERSION, "LC_BUILD_VERSION"},
      {LC_LOAD_WEAK_DYLIB, "LC_LOAD_WEAK_DYLIB"},
      {LC_RPATH, "LC_RPATH"},
      {LC_REEXPORT_DYLIB, "LC_REEXPORT_DYLIB"},
      {LC_DYLD_INFO_ONLY, "LC_DYLD_INFO_ONLY"},
      {LC_LOAD_UPWARD_DYLIB, "LC_LOAD_UPWARD_DYLIB"},
      {LC_MAIN, "LC_MAIN"},
      {LC_DYLD_EXPORTS_TRIE, "LC_DYLD_EXPORTS_TRIE"},
      {LC_DYLD_CHAINED_FIXUPS, "LC_DYLD_CHAINED_FIXUPS"}};
  auto it = names.find(cmd);
  return it != names.end() ? it->second : fmt("0x%x", cmd);
}

Fail unsupportedCmd(const std::string& path, uint32_t cmd) {
  return Fail(EXIT_BAD_IMAGE, path + ": load command " + lcName(cmd) + " is not supported");
}

bool isHarmlessCmd(uint32_t c) {
  switch (c) {
    case LC_SYMTAB:
    case LC_DYSYMTAB:
    case LC_UUID:
    case LC_VERSION_MIN_MACOSX:
    case LC_VERSION_MIN_IPHONEOS:
    case LC_VERSION_MIN_WATCHOS:
    case LC_FUNCTION_STARTS:
    case LC_DATA_IN_CODE:
    case LC_SOURCE_VERSION:
    case LC_BUILD_VERSION:
    case LC_ENCRYPTION_INFO_64:
    case LC_ENCRYPTION_INFO:
    case LC_RPATH:
    case LC_CODE_SIGNATURE:
      return true;
  }

  return false;
}

bool isDylibHarmlessCmd(uint32_t c) {
  if (isHarmlessCmd(c)) {
    return true;
  }

  switch (c) {
    case LC_ID_DYLIB:
    case LC_DYLD_EXPORTS_TRIE:
    case LC_SEGMENT_SPLIT_INFO:
    case LC_DYLIB_CODE_SIGN_DRS:
    case LC_LINKER_OPTIMIZATION_HINT:
    case LC_VERSION_MIN_TVOS:
    case LC_NOTE:
    case LC_SUB_CLIENT:
    case LC_SUB_FRAMEWORK:
    case LC_SUB_UMBRELLA:
    case LC_SUB_LIBRARY:
      return true;
  }

  return false;
}

static std::string g_openedPath;
static int g_openedFd = -1;

void useOpenedProgram(const std::string& path, int fd) {
  g_openedPath = path;
  g_openedFd = fd;
}

// A copy of the descriptor of the opened program (at offset 0), or the file itself.
static int openRead(const std::string& path) {
  if (g_openedFd >= 0 && path == g_openedPath) {
    int fd = fcntl(g_openedFd, F_DUPFD_CLOEXEC, 0);

    if (fd >= 0 && lseek(fd, 0, SEEK_SET) == 0) {
      return fd;
    }

    if (fd >= 0) {
      close(fd);
    }
  }

  return open(path.c_str(), O_RDONLY | O_CLOEXEC);
}

static Bytes readFile(const std::string& path) {
  int fd = openRead(path);

  if (fd < 0) {
    throw Fail(EXIT_BAD_IMAGE, "cannot read " + path + ": " + strerror(errno));
  }

  struct stat st;
  Bytes d;

  if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) &&
      st.st_size > 0) { // map the file, private (nothing is read up front)
    auto fm = std::make_shared<FileMap>();
    fm->len = (size_t)st.st_size;
    fm->base = mmap(nullptr, fm->len, PROT_READ, MAP_PRIVATE, fd, 0);

    if (fm->base != MAP_FAILED) {
      fm->fd = fd;
      d = Bytes::view(fm, 0, fm->len);
    }
  }

  if (!d.mapped()) { // a pipe, or no mapping: read it
    FILE* f = fdopen(fd, "rb");
    uint8_t buf[65536];
    size_t n;

    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
      d.insert(d.end(), buf, buf + n);
    }

    int e = errno;
    bool err = ferror(f);
    fclose(f);

    if (err) {
      throw Fail(EXIT_BAD_IMAGE, "cannot read " + path + ": " + strerror(e));
    }
  }

  return d;
}

static bool isFat(const Bytes& d) {
  return d.size() >= 8 && d[0] == 0xca && d[1] == 0xfe && d[2] == 0xba && d[3] == 0xbe;
}

static uint32_t be32(const Bytes& d, uint64_t o) {
  return d.size() >= o + 4 ? ((uint32_t)d[o] << 24 | d[o + 1] << 16 | d[o + 2] << 8 | d[o + 3])
                           : 0u;
}

// Calls F(cputype, cpusubtype, slice) for each slice of the fat file D that lies inside the file.
template <class F> static void forEachSlice(const Bytes& d, F f) {
  uint32_t cnt = be32(d, 4);

  for (uint32_t k = 0; k < cnt; k++) {
    uint64_t o = 8 + 20 * (uint64_t)k;
    uint32_t ct = be32(d, o), st = be32(d, o + 4), off = be32(d, o + 8), size = be32(d, o + 12);

    if (off <= d.size() && size <= d.size() - off) {
      f(ct, st, d.slice(off, size));
    }
  }
}

struct ArchName {
  const char* name;
  uint32_t cpu, sub;
  const char* model; // the CPU model of --arch NAME without --cpu
};

static const ArchName ARCH_NAMES[] = {
    {"armv6", CPU_TYPE_ARM, ARM_V6, "1176"},   {"armv7", CPU_TYPE_ARM, ARM_V7, "a8"},
    {"armv7s", CPU_TYPE_ARM, ARM_V7S, "a15"},  {"armv7k", CPU_TYPE_ARM, ARM_V7K, "a7"},
    {"arm64", CPU_TYPE_ARM64, 0, "max"},       {"arm64_32", CPU_TYPE_ARM64_32, 1, "max"},
    {"x86_64", CPU_TYPE_X86_64, 3, "haswell"}, {"x86_64h", CPU_TYPE_X86_64, 8, "haswell"},
};

const char* archCpuModel(const std::string& name) {
  for (const auto& a : ARCH_NAMES) {
    if (name == a.name) {
      return a.model;
    }
  }

  return nullptr;
}

static std::string sliceName(uint32_t cpu, uint32_t sub) {
  sub &= 0xffffff;

  for (const auto& a : ARCH_NAMES) {
    if (cpu == a.cpu && sub == a.sub) {
      return a.name;
    }
  }

  if (cpu == CPU_TYPE_ARM64 && sub == CPU_SUBTYPE_ARM64E) {
    return "arm64e";
  }

  return fmt("cputype 0x%x subtype %u", cpu, sub);
}

std::string imageArchs(const std::string& path) {
  Bytes d = readFile(path);
  std::string s;

  if (isFat(d)) {
    forEachSlice(d, [&](uint32_t ct, uint32_t st, const Bytes&) {
      s += (s.empty() ? "" : ", ") + sliceName(ct, st);
    });
  } else if (d.size() >= 12 && (get<uint32_t>(d, 0) == MH_MAGIC || get<uint32_t>(d, 0) == MH_MAGIC_64)) {
    s = sliceName(get<uint32_t>(d, 4), get<uint32_t>(d, 8));
  }

  return s.empty() ? "no Mach-O slices" : s;
}

Bytes readArchImage(const std::string& path, const std::string& arch) {
  const ArchName* an = nullptr;

  for (const auto& a : ARCH_NAMES) {
    if (arch == a.name) {
      an = &a;
    }
  }

  if (!an) {
    throw Fail(EXIT_BAD_IMAGE, "unknown architecture: " + arch);
  }

  Bytes d = readFile(path), found;
  auto match = [&](uint32_t ct, uint32_t st) { return ct == an->cpu && (st & 0xffffff) == an->sub; };

  if (isFat(d)) {
    forEachSlice(d, [&](uint32_t ct, uint32_t st, const Bytes& sl) {
      if (found.empty() && match(ct, st)) {
        found = sl;
      }
    });
  } else if (d.size() >= 12 && match(get<uint32_t>(d, 4), get<uint32_t>(d, 8))) {
    found = d;
  }

  if (found.empty()) {
    throw Fail(EXIT_BAD_IMAGE, path + ": no " + arch + " slice (has " + imageArchs(path) + ")");
  }

  return found;
}

Bytes readDylibImage(const std::string& path, uint32_t cpu, uint32_t sub, int want) {
  Bytes d = readFile(path);

  if (!isFat(d)) {
    return d;
  }

  std::unordered_map<uint32_t, Bytes> arm; // by subtype
  Bytes same, other;                       // the subtype of the program, another subtype

  forEachSlice(d, [&](uint32_t ct, uint32_t st, const Bytes& sl) {
    st &= 0xffffff;

    if (ct == cpu && cpu == CPU_TYPE_ARM) {
      arm.emplace(st, sl);
    } else if (ct == cpu && st == (sub & 0xffffff) && same.empty()) {
      same = sl;
    } else if (ct == cpu && other.empty()) {
      other = sl;
    }
  });

  if (cpu == CPU_TYPE_ARM) {
    // The subtypes that the processor runs, best first. armv7k has another ABI.
    std::vector<int> order = {ARM_V6};

    if (want == ARM_V7) {
      order = {ARM_V7, ARM_V6};
    } else if (want == ARM_V7S) {
      order = {ARM_V7S, ARM_V7, ARM_V6};
    } else if (want == ARM_V7K) {
      order = {ARM_V7K};
    }

    for (int s : order) {
      auto it = arm.find(s);

      if (it != arm.end() && !it->second.empty()) {
        return it->second;
      }
    }
  } else if (!same.empty() || !other.empty()) {
    return same.empty() ? other : same;
  }

  throw Fail(EXIT_BAD_IMAGE, path + ": no slice for " + sliceName(cpu, sub) + " (has " +
                                 imageArchs(path) + ")");
}

Bytes readImage(const std::string& path, int want, bool arm64, bool x86) {
  Bytes d = readFile(path);

  if (isFat(d)) {
    std::unordered_map<uint32_t, Bytes> slices; // ARM32 by subtype
    Bytes s64, s32, sx;
    bool h64 = false, h32 = false, hx = false, sxh = false;

    forEachSlice(d, [&](uint32_t ct, uint32_t st, const Bytes& sl) {
      if (ct == CPU_TYPE_ARM) {
        slices[st & 0xffffff] = sl;
      } else if (ct == CPU_TYPE_ARM64 && !h64) {
        s64 = sl;
        h64 = true;
      } else if (ct == CPU_TYPE_ARM64_32 && !h32) {
        s32 = sl;
        h32 = true;
      }

      // x86_64h (subtype 8) needs AVX2 and FMA, which Unicorn lacks: take the plain x86_64 slice if
      // there is one.
      else if (ct == CPU_TYPE_X86_64 && (!hx || (sxh && (st & 0xffffff) != CPU_SUBTYPE_X86_64_H))) {
        sx = sl;
        hx = true;
        sxh = (st & 0xffffff) == CPU_SUBTYPE_X86_64_H;
      }
    });

    auto arm = [&]() -> Bytes* {
      for (int s : std::initializer_list<int>{want, ARM_V7, ARM_V7S, ARM_V7K}) {
        auto it = slices.find(s);

        if (it != slices.end() && !it->second.empty()) {
          return &it->second;
        }
      }

      return nullptr;
    };
    Bytes none;

    if (x86) {
      return sx;
    }

    if (arm64) {
      if (!s64.empty()) {
        return s64;
      }

      if (!s32.empty()) {
        return s32;
      }

      if (Bytes* a = arm()) {
        return *a;
      }

      return sx;
    }

    if (Bytes* a = arm()) {
      return *a;
    }

    if (!s64.empty()) {
      return s64;
    }

    if (!s32.empty()) {
      return s32;
    }

    return sx;
  }

  return d;
}

static bool header2(const Bytes& d, uint32_t& magic, uint32_t& cpu) {
  if (d.size() < 12) {
    return false;
  }

  magic = get<uint32_t>(d, 0);
  cpu = get<uint32_t>(d, 4);
  return true;
}

bool imageIs64(const Bytes& d) {
  uint32_t m, c;
  return header2(d, m, c) && m == MH_MAGIC_64 && c == CPU_TYPE_ARM64;
}

bool imageIsX86(const Bytes& d) {
  uint32_t m, c;
  return header2(d, m, c) && m == MH_MAGIC_64 && c == CPU_TYPE_X86_64;
}

bool imageIsA32(const Bytes& d) {
  uint32_t m, c;
  return header2(d, m, c) && m == MH_MAGIC && c == CPU_TYPE_ARM64_32;
}

bool isDynamic(const Bytes& d) {
  if (imageIs64(d) || imageIsX86(d)) {
    return get<uint32_t>(d, 24) & MH_DYLDLINK;
  }

  uint32_t m, c;
  if (d.size() < 28 || !header2(d, m, c) || m != MH_MAGIC ||
      (c != CPU_TYPE_ARM && c != CPU_TYPE_ARM64_32)) {
    return false;
  }

  return get<uint32_t>(d, 24) & MH_DYLDLINK;
}

std::string defaultCpu(const std::string& path, bool native) {
  int fd = openRead(path);
  FILE* f = fd >= 0 ? fdopen(fd, "rb") : nullptr;

  if (!f) {
    if (fd >= 0) {
      close(fd);
    }

    return "a8";
  }

  uint32_t h[3];
  size_t n = fread(h, 4, 3, f);
  fclose(f);

  if (n != 3) {
    return "a8";
  }

  uint32_t magic = h[0], cpu = h[1], sub = h[2];
  if (native && magic == 0xbebafeca) { // FAT_MAGIC, big endian
#ifdef __x86_64__
    return "haswell";
#else
    return "max";
#endif
  }

  if (magic == MH_MAGIC_64 && cpu == CPU_TYPE_ARM64) {
    return "max";
  }

  if (magic == MH_MAGIC_64 && cpu == CPU_TYPE_X86_64) {
    return "haswell";
  }

  if (magic == MH_MAGIC && cpu == CPU_TYPE_ARM64_32) {
    return "max";
  }

  if (magic != MH_MAGIC || cpu != CPU_TYPE_ARM) {
    return "a8";
  }

  switch (sub & 0xffffff) {
    case ARM_V6:
      return "1176";
    case ARM_V7S:
      return "a15";
    case ARM_V7K:
      return "a7";
  }

  return "a8";
}

static std::string name16(const Bytes& d, uint64_t o) {
  if (o + 16 > d.size()) {
    throw Fail(EXIT_BAD_IMAGE, "truncated Mach-O file");
  }

  return std::string((const char*)d.data() + o, strnlen((const char*)d.data() + o, 16));
}

std::vector<SegInfo> machoSegments(const Bytes& d) {
  bool a32 = get<uint32_t>(d, 0) == MH_MAGIC;

  LoadCommands commands(d, a32 ? 28 : 32);
  uint32_t cmd;
  uint64_t o;
  std::vector<SegInfo> out;

  while (commands.next(cmd, o)) {
    if (cmd == LC_SEGMENT || cmd == LC_SEGMENT_64) {
      SegInfo s;
      s.name = name16(d, o + 8);
      uint64_t first, ssize;
      uint32_t nsects;

      if (a32) {
        s.vmaddr = get<uint32_t>(d, o + 24);
        s.vmsize = get<uint32_t>(d, o + 28);
        first = o + 56;
        nsects = get<uint32_t>(d, o + 48);
        ssize = 68;
      } else {
        s.vmaddr = get<uint64_t>(d, o + 24);
        s.vmsize = get<uint64_t>(d, o + 32);
        first = o + 72;
        nsects = get<uint32_t>(d, o + 64);
        ssize = 80;
      }

      for (uint32_t k = 0; k < nsects; k++) {
        uint64_t sp = first + ssize * k;
        Section sec;
        sec.name = name16(d, sp);

        if (a32) {
          sec.addr = get<uint32_t>(d, sp + 32);
          sec.size = get<uint32_t>(d, sp + 36);
          sec.align = get<uint32_t>(d, sp + 44);
          sec.type = get<uint32_t>(d, sp + 56) & 0xff;
        } else {
          sec.addr = get<uint64_t>(d, sp + 32);
          sec.size = get<uint64_t>(d, sp + 40);
          sec.align = get<uint32_t>(d, sp + 52);
          sec.type = get<uint32_t>(d, sp + 64) & 0xff;
        }

        s.secs.push_back(sec);
      }

      out.push_back(s);
    }
  }

  return out;
}

static SymMap symbolsOf(const Bytes& d, bool wide, bool thumb) {

  LoadCommands commands(d, wide ? 32 : 28);
  uint32_t cmd;
  uint64_t o;
  SymMap out;

  while (commands.next(cmd, o)) {
    if (cmd == LC_SYMTAB) {
      uint32_t symoff = get<uint32_t>(d, o + 8), nsyms = get<uint32_t>(d, o + 12),
               stroff = get<uint32_t>(d, o + 16);
      out.reserve(nsyms);
      uint64_t step = wide ? 16 : 12;

      for (uint32_t k = 0; k < nsyms; k++) {
        uint64_t s = symoff + step * k;
        uint32_t strx = get<uint32_t>(d, s);
        uint8_t typ = get<uint8_t>(d, s + 4);

        if (typ != 0x0f) {
          continue; // N_SECT and N_EXT, not N_PEXT and not a debugging symbol
        }

        uint16_t desc = get<uint16_t>(d, s + 6);
        uint64_t value = wide ? get<uint64_t>(d, s + 8) : get<uint32_t>(d, s + 8);

        if (!wide && thumb && (desc & 8)) {
          value |= 1;
        }

        out[cstrAt(d, stroff + (uint64_t)strx)] = value;
      }

      return out;
    }
  }

  return out;
}

SymMap machoSymbols(const Bytes& d) {
  if (get<uint32_t>(d, 0) == MH_MAGIC) {
    return symbolsOf(d, false, false);
  }

  return symbolsOf(d, true, false);
}

SymMap machoSymbols32(const Bytes& d, bool thumb) {
  return symbolsOf(d, false, thumb);
}

bool tlsRange(const Bytes& d, TlsRange& r) {
  bool have_lo = false, have_vars = false, have_init = false;
  uint64_t lo = 0, hi = 0, init = 0, vlo = 0, vhi = 0, align = 1;

  for (auto& seg : machoSegments(d)) {
    for (auto& s : seg.secs) {
      if (s.type == S_THREAD_LOCAL_REGULAR || s.type == S_THREAD_LOCAL_ZEROFILL) {
        if (!have_lo || s.addr < lo) {
          lo = s.addr;
        }

        if (!have_lo || s.addr + s.size > hi) {
          hi = s.addr + s.size;
        }

        have_lo = true;
        if (s.align < 32 && ((uint64_t)1 << s.align) > align) {
          align = (uint64_t)1 << s.align;
        }

        if (s.type == S_THREAD_LOCAL_REGULAR) {
          init += s.size;
          have_init = true;
        }
      } else if (s.type == S_THREAD_LOCAL_VARIABLES) {
        vlo = s.addr;
        vhi = s.addr + s.size;
        have_vars = true;
      }
    }
  }

  (void)have_init;
  if (!have_lo || !have_vars) {
    return false;
  }

  r = TlsRange{vlo, vhi, lo, init, hi - lo, align};
  return true;
}

std::string systemDir64(const Bytes& d, const std::string& arch) {
  static const std::unordered_map<uint32_t, const char*> plat = {
      {1, "macos"},    {3, "tvos"},        {4, "watchos"}, {6, "macabi"},   {7, "ios-sim"},
      {8, "tvos-sim"}, {9, "watchos-sim"}, {11, "xros"},   {12, "xros-sim"}};

  LoadCommands commands(d, 32);
  uint32_t cmd;
  uint64_t o;

  while (commands.next(cmd, o)) {
    if (cmd == LC_BUILD_VERSION) {
      auto it = plat.find(get<uint32_t>(d, o + 8));

      if (it != plat.end()) {
        std::string dir = arch + "-" + it->second;
        struct stat st;

        if (stat((g_rt_dir + "/" + dir + "/libsystem").c_str(), &st) == 0) {
          return dir;
        }
      }
    }
  }

  return arch;
}

int segmentProtection(int initprot) {
  return (initprot & 1 ? MEM_R : 0) | (initprot & 2 ? MEM_W : 0) | (initprot & 4 ? MEM_X : 0);
}

uint64_t loadMacho(Memory& mem, const Bytes& d, const std::string& path, int bits) {
  if (d.size() < 28) {
    throw Fail(EXIT_BAD_IMAGE, path + ": too short for a Mach-O file");
  }

  uint32_t magic = get<uint32_t>(d, 0), cpu = get<uint32_t>(d, 4), sub = get<uint32_t>(d, 8),
           ftype = get<uint32_t>(d, 12), flags = get<uint32_t>(d, 24);
  if (bits == 64) {
    if (magic != MH_MAGIC_64 || (cpu != CPU_TYPE_ARM64 && cpu != CPU_TYPE_X86_64)) {
      throw Fail(EXIT_BAD_IMAGE, path + ": not an arm64 or x86_64 Mach-O file");
    }

    if (cpu == CPU_TYPE_ARM64 && (sub & 0xffffff) == CPU_SUBTYPE_ARM64E) {
      throw Fail(EXIT_BAD_IMAGE,
                 path + ": arm64e images are not supported (pointer authentication)");
    }
  } else if (magic != MH_MAGIC || (cpu != CPU_TYPE_ARM && cpu != CPU_TYPE_ARM64_32)) {
    throw Fail(EXIT_BAD_IMAGE, path + ": not a 32-bit ARM, arm64 or arm64_32 Mach-O file");
  }

  bool a32 = bits == 32 && cpu == CPU_TYPE_ARM64_32;
  if (ftype != MH_EXECUTE) {
    throw Fail(EXIT_BAD_IMAGE, fmt("%s: not an executable (filetype %d)", path.c_str(), ftype));
  }

  if (flags & MH_PIE) {
    throw Fail(EXIT_BAD_IMAGE, path + ": PIE images are not supported (link with -no_pie)");
  }

  if (flags & MH_DYLDLINK) {
    throw Fail(EXIT_BAD_IMAGE, path + ": dyld-linked image (link with -static)");
  }

  LoadCommands commands(d, bits == 32 ? 28 : 32);
  uint32_t cmd;
  uint64_t o;
  bool have_entry = false;
  uint64_t entry = 0;

  struct Seg {
    std::string name;
    uint64_t vmaddr, vmsize, fileoff, filesize;
    int initprot;
  };

  std::vector<Seg> segs;

  while (commands.next(cmd, o)) {
    if (cmd == (bits == 32 ? LC_SEGMENT : LC_SEGMENT_64)) {
      Seg s;
      s.name = name16(d, o + 8);

      if (bits == 32) {
        s.vmaddr = get<uint32_t>(d, o + 24);
        s.vmsize = get<uint32_t>(d, o + 28);
        s.fileoff = get<uint32_t>(d, o + 32);
        s.filesize = get<uint32_t>(d, o + 36);
        s.initprot = get<uint32_t>(d, o + 44);
      } else {
        s.vmaddr = get<uint64_t>(d, o + 24);
        s.vmsize = get<uint64_t>(d, o + 32);
        s.fileoff = get<uint64_t>(d, o + 40);
        s.filesize = get<uint64_t>(d, o + 48);
        s.initprot = get<int32_t>(d, o + 60);
      }

      segs.push_back(s);
    } else if (cmd == LC_UNIXTHREAD && bits == 64 && cpu == CPU_TYPE_X86_64) {
      uint32_t flavor = get<uint32_t>(d, o + 8), count = get<uint32_t>(d, o + 12);

      if (flavor != X86_THREAD_STATE64 || count < 42) {
        throw Fail(EXIT_BAD_IMAGE,
                   fmt("%s: unexpected thread state flavor %d", path.c_str(), flavor));
      }

      entry = get<uint64_t>(d, o + 16 + 8 * 16);
      have_entry = true;
    } else if (cmd == LC_UNIXTHREAD && (bits == 64 || a32)) {
      uint32_t flavor = get<uint32_t>(d, o + 8), count = get<uint32_t>(d, o + 12);

      if (flavor != ARM_THREAD_STATE64 || count < 68) {
        throw Fail(EXIT_BAD_IMAGE,
                   fmt("%s: unexpected thread state flavor %d", path.c_str(), flavor));
      }

      entry = get<uint64_t>(d, o + 16 + 8 * 32);
      have_entry = true;
    } else if (cmd == LC_UNIXTHREAD) {
      uint32_t flavor = get<uint32_t>(d, o + 8), count = get<uint32_t>(d, o + 12);

      if (flavor != 1 || count < 17) {
        throw Fail(EXIT_BAD_IMAGE,
                   fmt("%s: unexpected thread state flavor %d", path.c_str(), flavor));
      }

      entry = get<uint32_t>(d, o + 16 + 4 * 15);
      if (get<uint32_t>(d, o + 16 + 4 * 16) & 0x20) {
        entry |= 1;
      }

      have_entry = true;
    } else if (!isHarmlessCmd(cmd)) {
      throw unsupportedCmd(path, cmd);
    }
  }

  if (!have_entry) {
    throw Fail(EXIT_BAD_IMAGE, path + ": no LC_UNIXTHREAD");
  }

  for (auto& s : segs) {
    if (s.vmsize == 0 || s.name == "__PAGEZERO") {
      continue;
    }

    if (s.vmaddr & (PAGE - 1)) {
      throw Fail(EXIT_BAD_IMAGE, path + ": segment " + s.name + " is not page aligned");
    }

    if (s.fileoff + s.filesize > d.size()) {
      throw Fail(EXIT_BAD_IMAGE, path + ": segment " + s.name + " exceeds the file");
    }

    if (s.vmaddr + s.vmsize >= STACK_TOP - g_stack_size && s.vmaddr < STACK_TOP + PAGE) {
      throw Fail(EXIT_BAD_IMAGE, path + ": segment " + s.name + " overlaps the stack");
    }

    if (inHeap(s.vmaddr) || inHeap(s.vmaddr + s.vmsize - 1)) {
      throw Fail(EXIT_BAD_IMAGE, path + ": segment " + s.name + " overlaps the heap area");
    }

    uint64_t size = roundup(s.vmsize);

    // Write while the pages are writable, then apply the segment's protection.
    mem.mmapOrDie(s.vmaddr, size, MEM_ALL);
    mem.mustWrite(s.vmaddr, d.data() + s.fileoff, s.filesize);

    if (!mem.protect(s.vmaddr, size, segmentProtection(s.initprot))) {
      throw Fail(EXIT_INTERNAL, "internal error: mem_protect");
    }
  }

  return entry;
}

uint64_t loadImage(Memory& mem, const Bytes& d, const std::string& path) {
  if (imageIs64(d) || imageIsX86(d)) {
    return loadMacho(mem, d, path, 64);
  }

  return loadMacho(mem, d, path, 32);
}

bool hasHostSlice(const std::string& path) {
#ifdef __linux__
  Bytes d;

  try {
    d = readFile(path);
  } catch (Fail&) {
    return false;
  }

#ifdef __x86_64__
  auto runs = [](uint32_t ct) { return ct == CPU_TYPE_X86_64; };
#else
  auto runs = [](uint32_t ct) { return ct == CPU_TYPE_ARM64 || ct == CPU_TYPE_ARM64_32 || ct == CPU_TYPE_ARM; };
#endif
  bool found = false;

  if (isFat(d)) {
    forEachSlice(d, [&](uint32_t ct, uint32_t, const Bytes&) { found = found || runs(ct); });
  } else if (d.size() >= 12 && (get<uint32_t>(d, 0) == MH_MAGIC || get<uint32_t>(d, 0) == MH_MAGIC_64)) {
    found = runs(get<uint32_t>(d, 4));
  }

  return found;
#else
  (void)path;
  return false;
#endif
}
