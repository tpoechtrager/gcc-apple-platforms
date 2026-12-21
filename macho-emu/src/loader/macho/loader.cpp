#include "support/path.h"
#include "macho/loader.h"
#include <climits>
#include <cstdlib>
#include <functional>
#include <sys/stat.h>
#include <unistd.h>

static const uint64_t DYLIB_BASE64 =
    0x300000000ull; // dylibs of an arm64 program, one after the other
static const uint64_t DYLIB_BASE32 = 0x78000000ull; // dylibs of a 32-bit program, above the stack

// The C library image in the list of dependencies of an image: a sentinel, never dereferenced.
static char standin_obj;
static Image* const STANDIN = reinterpret_cast<Image*>(&standin_obj);

DynLoader::DynLoader(Memory& m, const SymMap& s, const ArchInfo& arch, const CpuModel& model,
                     const std::vector<std::string>& dirs, const std::string& rt)
    : mem(m), syms(s), wide(arch.wide),
      want(model.subtype), libDirs(dirs), rtDir(rt), page(arch.page) {
  // Lazy pointers are bound at once, so the binder is never called.
  auto it = s.find("_abort");
  syms["dyld_stub_binder"] = it == s.end() ? 0 : it->second;
  nextBase = wide ? DYLIB_BASE64 : DYLIB_BASE32;
}

// ---- finding and mapping ----
std::string DynLoader::expand(const std::string& p, Image* img) {
  static const std::string lp = "@loader_path", ep = "@executable_path";

  if (p.compare(0, lp.size(), lp) == 0) {
    return dirnameOf(abspath(img->path)) + p.substr(lp.size());
  }

  if (p.compare(0, ep.size(), ep) == 0) {
    return dirnameOf(abspath(images[0]->path)) + p.substr(ep.size());
  }

  return p;
}

static std::string baseName(const std::string& p) {
  size_t i = p.rfind('/');
  return i == std::string::npos ? p : p.substr(i + 1);
}

std::vector<std::string> DynLoader::candidates(const std::string& name, Image* img) {
  std::vector<std::string> out;
  auto starts = [&](const char* s) { return name.compare(0, strlen(s), s) == 0; };

  if (starts("@rpath/")) {
    std::string rest = name.substr(7);

    for (Image* k = img; k;
         k = k->loader) { // the rpaths of the image, then those of the images that loaded it
      for (auto& r : k->rpaths) {
        out.push_back(joinPath(expand(r, k), rest));
      }
    }

    for (auto& dd : libDirs) {
      out.push_back(joinPath(dd, rest));
    }
  } else if (starts("@loader_path/") || starts("@executable_path/")) {
    out.push_back(expand(name, img));

    for (auto& dd : libDirs) {
      out.push_back(joinPath(dd, baseName(name)));
    }
  } else {
    out.push_back(name);

    for (auto& dd : libDirs) {
      out.push_back(joinPath(dd, baseName(name)));
    }

    // /usr/lib/libc++.1.dylib and the like: the dylibs that build.sh puts into the runtime directory. The
    // frameworks that it stands in for (Foundation, CoreFoundation, CoreAnalytics) are found by their file name too.
    if (starts("/usr/lib/") || starts("/System/Library/")) {
      out.push_back(joinPath(rtDir, baseName(name)));
    }
  }

  return out;
}

static bool isFile(const std::string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static std::string realPath(const std::string& p) {
  char buf[PATH_MAX];
  return realpath(p.c_str(), buf) ? std::string(buf) : abspath(p);
}

Image* DynLoader::find(const std::string& name, Image* img, bool& found) {
  static const char* provided[] = {"/usr/lib/libSystem.B.dylib", "/usr/lib/libunwind.dylib",
                                   "/usr/lib/libiconv.2.dylib", "/usr/lib/libgcc_s.1.dylib",
                                   "@loader_path/libatomic.1.dylib"};
  found = true;

  for (const char* p : provided) {
    if (name == p) {
      return STANDIN;
    }
  }

  for (Image* k : images) {
    if (k->install == name) {
      return k;
    }
  }

  for (auto& c : candidates(name, img)) {
    if (isFile(c)) {
      std::string real = realPath(c);
      auto it = byPath.find(real);

      if (it != byPath.end()) {
        return it->second;
      }

      return loadDylib(c, real, img);
    }
  }

  // The real libgcc_s is used when it is found; without it the stand-in serves.
  if (baseName(name).compare(0, 9, "libgcc_s.") == 0) {
    return STANDIN;
  }

  found = false;
  return nullptr;
}

static const char* armName(uint32_t sub) {
  switch (sub) {
    case ARM_V6:
      return "armv6";
    case ARM_V7:
      return "armv7";
    case ARM_V7S:
      return "armv7s";
    case ARM_V7K:
      return "armv7k";
  }

  return nullptr;
}

static std::string armNameStr(uint32_t sub) {
  const char* n = armName(sub);
  return n ? n : fmt("ARM subtype %u", sub);
}

Image* DynLoader::loadDylib(const std::string& path, const std::string& real, Image* loader) {
  Image* main = images[0];
  Bytes d = readDylibImage(path, main->cpu, main->sub, want);

  if (d.size() < 32) {
    throw Fail(EXIT_BAD_IMAGE, path + ": not a Mach-O file for this architecture");
  }

  uint32_t magic = get<uint32_t>(d, 0), cpu = get<uint32_t>(d, 4),
           sub = get<uint32_t>(d, 8) & 0xffffff;

  if (cpu != main->cpu || magic != (wide ? MH_MAGIC_64 : MH_MAGIC)) {
    throw Fail(EXIT_BAD_IMAGE, path + ": not a dylib of the architecture of " + main->path);
  }

  if (cpu == CPU_TYPE_ARM) { // the subtypes that a processor runs; armv7k has another ABI
    bool ok = false;

    switch (want) {
      case ARM_V6:
        ok = sub == ARM_V6;
        break;

      case ARM_V7:
        ok = sub == ARM_V6 || sub == ARM_V7;
        break;

      case ARM_V7S:
        ok = sub == ARM_V6 || sub == ARM_V7 || sub == ARM_V7S;
        break;

      case ARM_V7K:
        ok = sub == ARM_V7K;
        break;
    }

    if (!ok || (sub == ARM_V7K) != (main->sub == ARM_V7K)) {
      throw Fail(EXIT_BAD_IMAGE, path + ": a dylib for " + armNameStr(sub) +
                                     ", which a program for " + armNameStr(main->sub) +
                                     " on this processor cannot use");
    }
  }

  owned.emplace_back(new Image(path, std::move(d), wide));
  Image* img = owned.back().get();

  if (img->ftype != MH_DYLIB) {
    throw Fail(EXIT_BAD_IMAGE, fmt("%s: not a dylib (filetype %u)", path.c_str(), img->ftype));
  }

  img->loader = loader;

  // Place it: all segments keep their distance, the dylib starts at the next free address.
  uint64_t lo = ~0ull;

  for (auto& s : img->segs) {
    if (s.name != "__PAGEZERO" && s.vmsize) {
      lo = std::min(lo, s.vmaddr);
    }
  }

  uint64_t size = roundup(img->segEnd() - lo, page);
  uint64_t b = roundup(nextBase, 0x10000);
  img->slide = b - lo;
  nextBase = b + size + 0x10000;
  map(img);
  images.push_back(img);
  byPath[real] = img;
  return img;
}

void DynLoader::map(Image* img) {
  for (size_t si = 0; si < img->segs.size(); si++) {
    SegCmd& s = img->segs[si];

    if (s.vmsize == 0 || s.name == "__PAGEZERO") {
      continue;
    }

    uint64_t addr = s.vmaddr + img->slide;
    if (s.vmaddr & (page - 1)) {
      throw Fail(EXIT_BAD_IMAGE, img->path + ": segment " + s.name + " is not page aligned");
    }

    if (s.fileoff + s.filesize > img->d.size()) {
      throw Fail(EXIT_BAD_IMAGE, img->path + ": segment " + s.name + " exceeds the file");
    }

    if (((inHeap(addr) || inHeap(addr + s.vmsize - 1)) ||
         (addr + s.vmsize >= STACK_TOP - g_stack_size && addr < STACK_TOP + PAGE)) &&
        img->isMain()) {
      throw Fail(EXIT_BAD_IMAGE,
                 img->path + ": segment " + s.name + " overlaps the heap or the stack");
    }

    if (!mem.mapFile(addr, roundup(s.vmsize, page), MEM_ALL, img->d, s.fileoff, s.filesize,
                     (s.initprot & 2) != 0)) {
      throw Fail(EXIT_BAD_IMAGE, fmt("%s: segment %s at 0x%llx overlaps another image",
                                     img->path.c_str(), s.name.c_str(), (unsigned long long)addr));
    }
  }
}

void DynLoader::loadDeps(Image* img) {
  if (img->depsLoaded) {
    return;
  }

  img->depsLoaded = true;

  for (auto& dep : img->deps) {
    bool found;
    Image* r = find(dep.name, img, found);

    if (!found) {
      if (dep.kind == DEP_WEAK) {
        r = nullptr;
      } else if (dep.name.compare(0, 9, "/usr/lib/") == 0 ||
                 dep.name.compare(0, 8, "/System/") == 0) {
        const char* opt = dep.name == "/usr/lib/libc++.1.dylib" || dep.name == "/usr/lib/libc++abi.dylib"
                              ? " (build the runtime with make rt LIBCXX=1)"
                          : dep.name == "/usr/lib/libz.1.dylib" ? " (build the runtime with make rt ZLIB=1)"
                                                                : "";
        throw Fail(EXIT_BAD_IMAGE, img->path + ": needs " + dep.name +
                                       ", which is not in " + rtDir + " and which the C library of the emulator does not stand in for" +
                                       opt);
      } else {
        std::string list;

        for (auto& c : candidates(dep.name, img)) {
          list += (list.empty() ? "" : ", ") + c;
        }

        throw Fail(EXIT_BAD_IMAGE, img->path + ": needs " + dep.name +
                                       ", which was not found (searched " +
                                       (list.empty() ? "nowhere" : list) + ")");
      }
    }

    img->depImages.push_back(r);
  }

  for (size_t i = 0; i < img->depImages.size(); i++) {
    Image* r = img->depImages[i];

    if (r && r != STANDIN) {
      loadDeps(r);
    }
  }
}

// ---- symbols ----
bool DynLoader::search(Image* k, const std::string& name, uint64_t& addr, bool& weak,
                       std::unordered_set<Image*>* seen) {
  if (!k) {
    return false;
  }

  if (k == STANDIN) {
    auto it = syms.find(name);

    if (it == syms.end()) {
      return false;
    }

    addr = it->second;
    weak = false;
    return true;
  }

  if (k->findExport(name, addr, weak)) {
    return true;
  }

  std::unordered_set<Image*> local;
  if (!seen) {
    seen = &local;
  }

  seen->insert(k);

  for (size_t i = 0; i < k->deps.size() && i < k->depImages.size(); i++) {
    Image* di = k->depImages[i];

    if (k->deps[i].kind == DEP_REEXPORT && di && !seen->count(di) &&
        search(di, name, addr, weak, seen)) {
      return true;
    }
  }

  return false;
}

// Flat lookup stops at the first definition. Weak lookup keeps searching
// for a strong definition, falling back to the first weak one in load order.
bool DynLoader::lookup(Image* img, int64_t ordinal, const std::string& name, uint64_t& out) {
  uint64_t a;
  bool weak;

  if (ordinal == SpecialOrdinal::FlatLookup) {
    for (size_t i = 0; i <= images.size(); i++) {
      if (search(i < images.size() ? images[i] : STANDIN, name, a, weak)) {
        out = a;
        return true;
      }
    }

    return false;
  }

  if (ordinal == SpecialOrdinal::WeakLookup) {
    bool first = false;

    for (size_t i = 0; i <= images.size(); i++) {
      if (search(i < images.size() ? images[i] : STANDIN, name, a, weak)) {
        if (!weak) {
          out = a;
          return true;
        }

        if (!first) {
          out = a;
          first = true;
        }
      }
    }

    return first;
  }

  Image* k;
  if (ordinal == SpecialOrdinal::Self) {
    k = img;
  } else if (ordinal == SpecialOrdinal::MainExecutable) {
    k = images[0];
  } else if (ordinal > 0 && (uint64_t)ordinal <= img->depImages.size()) {
    k = img->depImages[ordinal - 1];
  } else {
    throw Fail(EXIT_BAD_IMAGE,
               fmt("%s: import of %s from dylib ordinal %lld, but the image has %zu dependencies",
                   img->path.c_str(), name.c_str(), (long long)ordinal, img->depImages.size()));
  }

  if (!search(k, name, a, weak)) {
    return false;
  }

  out = a;
  return true;
}

// A weak dependency that was not found: its imports are bound to 0.
bool DynLoader::missingDylib(Image* img, int64_t ordinal) {
  return ordinal > 0 && (uint64_t)ordinal <= img->depImages.size() &&
         img->depImages[ordinal - 1] == nullptr;
}

// ---- the whole program ----
uint64_t DynLoader::load(const Bytes& d, const std::string& path) {
  owned.emplace_back(new Image(path, d, wide));
  Image* mainimg = owned.back().get();

  if (mainimg->ftype != MH_EXECUTE) {
    throw Fail(EXIT_BAD_IMAGE,
               fmt("%s: not an executable (filetype %u)", path.c_str(), mainimg->ftype));
  }

  uint64_t main_sym = 0;
  bool main_weak;
  bool has_main = mainimg->findExport("_main", main_sym, main_weak);

  if (!mainimg->has_entryoff && !(mainimg->unixthread && has_main)) {
    throw Fail(EXIT_BAD_IMAGE, path + ": no LC_MAIN");
  }

  images.push_back(mainimg);
  byPath[realPath(path)] = mainimg;
  map(mainimg);
  loadDeps(mainimg);

  for (size_t i = 0; i < images.size(); i++) {
    fix(images[i]); // images are not added by fix
  }

  for (Image* img : images) {
    for (auto& s : img->segs) {
      if (s.vmsize == 0 || s.name == "__PAGEZERO") {
        continue;
      }

      if (!mem.protect(s.vmaddr + img->slide, roundup(s.vmsize, page),
                       segmentProtection(s.initprot))) {
        throw Fail(EXIT_INTERNAL, "internal error: mem_protect");
      }
    }
  }

  if (!mainimg->has_entryoff) {
    return main_sym;
  }

  uint64_t addr = mainimg->base + mainimg->slide + mainimg->entryoff;
  if (has_main && (main_sym & 1)) {
    addr |= 1;
  }

  return addr;
}

// The dylibs in the order of their initialization: the dependencies of an image before it.
std::vector<Image*> DynLoader::initOrder() {
  std::vector<Image*> done;
  std::unordered_set<Image*> seen;
  std::function<void(Image*)> visit = [&](Image* k) {
    if (!k || k == STANDIN || seen.count(k)) {
      return;
    }

    seen.insert(k);

    for (Image* di : k->depImages) {
      visit(di);
    }

    done.push_back(k);
  };
  visit(images[0]);
  std::vector<Image*> out;

  for (Image* k : done) {
    if (k != images[0]) {
      out.push_back(k);
    }
  }

  return out;
}
