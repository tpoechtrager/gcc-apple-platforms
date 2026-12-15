
// Dyld-linked programs: the program, the dylibs it links and the C library image that stands in for
// libSystem. Rebases and binds go into one buffer per segment, symbols are found through hash
// tables built once.
#pragma once
#include <memory>
#include <unordered_set>
#include "macho/macho.h"

enum DepKind { DEP_LOAD, DEP_WEAK, DEP_REEXPORT, DEP_UPWARD };

struct SegCmd {
  std::string name;
  uint64_t vmaddr, vmsize, fileoff, filesize;
  int initprot;
};

struct Dep {
  std::string name;
  DepKind kind;
};

// A Mach-O image that dyld would load: the program or a dylib. The load commands are parsed here;
// the image is mapped and fixed up by DynLoader.
class Image {
public:
  Image(const std::string& path, Bytes d, bool wide);

  bool isMain() const {
    return ftype == MH_EXECUTE;
  }

  // Name -> address (slid; bit 0 set for Thumb) of the external symbols this image defines, built
  // on first use.
  const SymMap& exports();

  // Address (slid; bit 0 set for Thumb) of the external symbol NAME this image defines. 64 bit and
  // arm64_32 images are searched in the export trie, 32-bit ARM images (Thumb bit) through the map
  // of all symbols (exports()).
  bool trieFind(uint64_t node, size_t pos, const std::string& name, uint64_t& addr, bool& weak,
                int depth);
  bool findExport(const std::string& name, uint64_t& addr, bool& weak);

  bool isWeakDef(const std::string& n) const {
    return weakDefs.count(n) != 0;
  }

  uint64_t segEnd() const; // highest address (as linked) of the mapped segments

  std::string path;
  Bytes d;
  bool wide;
  int w; // pointer size
  uint32_t cpu, ftype, flags, sub;
  bool thumb;
  std::vector<SegCmd> segs; // in the order of the load commands
  uint64_t base = 0;        // address of __TEXT as linked
  uint64_t slide = 0;
  std::string install;
  std::vector<Dep> deps;
  std::vector<Image*> depImages; // Image, STANDIN, or nullptr for a weak dependency that is missing
  std::vector<std::string> rpaths;
  bool has_info = false, hasChained = false;
  uint32_t info[10] = {0}; // LC_DYLD_INFO
  uint32_t chained[2] = {0};
  uint32_t trie[2] = {0}; // export trie (LC_DYLD_INFO or LC_DYLD_EXPORTS_TRIE): offset, size
  bool has_entryoff = false;
  uint64_t entryoff = 0;
  bool unixthread = false;
  bool has_symtab = false;
  uint32_t symtab[4] = {0};
  Image* loader = nullptr; // the image that loaded this one
  bool depsLoaded = false;

private:
  bool haveExports = false;
  SymMap exports_;
  std::unordered_set<std::string> weakDefs;
};
