#pragma once
#include "image.h"

// Positive ordinals index LC_LOAD_DYLIB commands, starting at one.
enum SpecialOrdinal : int64_t { Self = 0, MainExecutable = -1, FlatLookup = -2, WeakLookup = -3 };

enum FixupType { PointerFixup = 1 };

class DynLoader {
public:
  DynLoader(Memory& mem, const SymMap& syms, const ArchInfo& arch, const CpuModel& model,
            const std::vector<std::string>& libDirs, const std::string& rtDir);
  // Load the program D with its dylibs and bind everything. Returns the address of main.
  uint64_t load(const Bytes& d, const std::string& path);

  // Write the tables of the runtime (macho-runtime/crt/mod-init.c,
  // macho-runtime/dyld/dyld-images.c, macho-runtime/tls/tlv.c) into guest memory. LD is the image
  // of the C library, LSYMS its symbols.
  void publish(const Bytes& ld, const SymMap& lsyms);

private:
  Memory& mem;
  SymMap syms;
  bool wide;
  int want;
  std::vector<std::string> libDirs;
  std::string rtDir; // the runtime directory of the variant: the dylibs that stand in for /usr/lib
  uint64_t page;
  std::vector<std::unique_ptr<Image>> owned;
  std::vector<Image*> images; // the program first, then the dylibs in the order they were loaded
  uint64_t nextBase;
  std::unordered_map<std::string, Image*> byPath;

  std::string expand(const std::string& p, Image* img);
  std::vector<std::string> candidates(const std::string& name, Image* img);
  Image* find(const std::string& name, Image* img, bool& found);
  Image* loadDylib(const std::string& path, const std::string& real, Image* loader);
  void map(Image* img);
  void loadDeps(Image* img);
  bool search(Image* k, const std::string& name, uint64_t& addr, bool& weak,
              std::unordered_set<Image*>* seen = nullptr);
  bool lookup(Image* img, int64_t ordinal, const std::string& name, uint64_t& out);
  bool missingDylib(Image* img, int64_t ordinal);
  void fix(Image* img);
  void chainedFixups(Image* img);
  void classicFixups(Image* img);
  void rebase(Image* img, uint64_t off, uint64_t size);
  void undefined(Image* img, const std::vector<std::string>& missing);
  uint64_t rd(Image* img, uint64_t addr, int n);
  void wr(Image* img, uint64_t addr, uint64_t v, int n);
  uint64_t segAddr(Image* img, uint64_t segi, uint64_t off, int size);
  std::vector<Image*> initOrder();
};

// Tell the runtime (emu_tls_info, emu_images) about an image; used for the C library image and
// static programs.
bool setTls(Memory& mem, const Bytes& d, const SymMap& syms, int idx = 0, uint64_t slide = 0);
void setUnwind(Memory& mem, const Bytes& d, const SymMap& syms, int idx, const std::string& path);
