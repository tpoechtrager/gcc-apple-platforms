#include "support/path.h"
#include "macho/loader.h"
#include <climits>
#include <cstdlib>
#include <functional>

static const size_t IMAGE_NAME =
    200; // bytes of a name in emu_images (macho-runtime/dyld/dyld-images.c)
// The tables of the C library image (macho-runtime/dyld/dyld-images.c,
// macho-runtime/crt/mod-init.c, macho-runtime/tls/tlv.c) hold 256 entries (emu_images 256 plus an
// empty one). The loader itself has no limit; entries beyond these are not published.
static const size_t RT_TABLE_ENTRIES = 256;

// (__mod_init_func address, count, __init_offsets address, count, mach header) of IMG, slid.
static void initRanges(Image* img, uint64_t r[5]) {
  r[0] = r[1] = r[2] = r[3] = 0;

  for (auto& seg : machoSegments(img->d)) {
    for (auto& s : seg.secs) {
      if (s.type == 0x9) {
        r[0] = s.addr + img->slide;
        r[1] = s.size / img->w;
      } // S_MOD_INIT_FUNC_POINTERS
      else if (s.type == 0x16) {
        r[2] = s.addr + img->slide;
        r[3] = s.size / 4;
      } // S_INIT_FUNC_OFFSETS
    }
  }

  r[4] = img->base + img->slide;
}

static void packWords(Bytes& b, const uint64_t* v, int n, int w) {
  for (int i = 0; i < n; i++) {
    pushWord(b, v[i], w);
  }
}

// Tell the runtime (emu_images, macho-runtime/dyld/dyld-images.c) about image D as entry K: mach
// header, end, __eh_frame,
// __unwind_info, slide and name.
static void writeImage(Memory& mem, const SymMap& lsyms, int k, const Bytes& d,
                       const std::string& path, uint64_t slide) {
  int w = get<uint32_t>(d, 0) == MH_MAGIC ? 4 : 8;
  uint64_t mh = 0, end = 0, eh[2] = {0, 0}, ui[2] = {0, 0};

  for (auto& seg : machoSegments(d)) {
    if (seg.name == "__TEXT") {
      mh = seg.vmaddr;
    }

    if (seg.name != "__PAGEZERO" && seg.name != "__LINKEDIT") {
      end = std::max(end, seg.vmaddr + seg.vmsize);
    }

    for (auto& s : seg.secs) {
      if (s.name == "__eh_frame") {
        eh[0] = s.addr + slide;
        eh[1] = s.size;
      } else if (s.name == "__unwind_info") {
        ui[0] = s.addr + slide;
        ui[1] = s.size;
      }
    }
  }

  std::string name = abspath(path).substr(0, IMAGE_NAME - 1);
  uint64_t rec[7] = {mh + slide, end + slide, eh[0], eh[1], ui[0], ui[1], slide};
  Bytes b;
  packWords(b, rec, 7, w);
  b.insert(b.end(), (const uint8_t*)name.data(), (const uint8_t*)name.data() + name.size());
  b.resize(7 * w + IMAGE_NAME, 0);
  mem.mustWrite(lsyms.at("_emu_images") + (7 * w + IMAGE_NAME) * (uint64_t)k, b.data(), b.size());
}

bool setTls(Memory& mem, const Bytes& d, const SymMap& syms, int idx, uint64_t slide) {
  TlsRange r;

  if (!tlsRange(d, r)) {
    return false;
  }

  auto it = syms.find("_emu_tls_info");
  if (it != syms.end()) {
    int w = get<uint32_t>(d, 0) == MH_MAGIC ? 4 : 8; // runtime words: pointer size
    uint64_t v[6] = {r.vars_lo + slide, r.vars_hi + slide, r.lo + slide, r.init, r.total, r.align};
    Bytes b;
    packWords(b, v, 6, w);
    mem.mustWrite(it->second + 6ull * w * idx, b.data(), b.size());
  }

  return true;
}

void setUnwind(Memory& mem, const Bytes& d, const SymMap& syms, int idx, const std::string& path) {
  if (syms.count("_emu_images")) {
    writeImage(mem, syms, idx, d, path, 0);
  }
}

static bool tlsIn(const Bytes& d) {
  TlsRange r;
  return tlsRange(d, r);
}

void DynLoader::publish(const Bytes& ld, const SymMap& lsyms) {
  int w = images[0]->w;
  bool table_full = false;
  auto dep = lsyms.find("_emu_dep_init");

  if (dep != lsyms.end()) {
    int k = 0;

    for (Image* img : initOrder()) {
      uint64_t r[5];
      initRanges(img, r);

      if (r[1] || r[3]) {
        if ((size_t)k >= RT_TABLE_ENTRIES) {
          table_full = true;
          break;
        }

        Bytes b;
        packWords(b, r, 5, w);
        mem.mustWrite(dep->second + 5ull * w * k, b.data(), b.size());
        k++;
      }
    }
  }

  auto mi = lsyms.find("_emu_mod_init");
  if (mi != lsyms.end()) {
    uint64_t r[5];
    initRanges(images[0], r);
    Bytes b;
    packWords(b, r, 5, w);
    mem.mustWrite(mi->second, b.data(), b.size());
  }

  // images: the program, its dylibs, the C library image last
  if (lsyms.count("_emu_images")) {
    // the C library image goes last, but at most into the last entry
    for (size_t k = 0; k < images.size() && k < RT_TABLE_ENTRIES - 1; k++) {
      writeImage(mem, lsyms, (int)k, images[k]->d, images[k]->path, images[k]->slide);
    }

    if (images.size() > RT_TABLE_ENTRIES - 1) {
      table_full = true;
    }

    writeImage(mem, lsyms, (int)std::min(images.size(), RT_TABLE_ENTRIES - 1), ld,
               "libSystem.B.dylib", 0);
  }

  // thread-local variables
  int t = 0;

  for (Image* img : images) {
    if (tlsIn(img->d)) {
      if ((size_t)t >= RT_TABLE_ENTRIES - 1) {
        table_full = true;
        continue;
      }

      setTls(mem, img->d, lsyms, t++, img->slide);
    }
  }

  setTls(mem, ld, lsyms, t, 0);
  if (table_full) {
    fprintf(stderr,
            "emu-run: warning: the C library tables of the emulator hold %zu images; the others "
            "are not "
            "listed for dyld_image_count, the unwinder, thread-local variables and initializers\n",
            RT_TABLE_ENTRIES);
  }
}
