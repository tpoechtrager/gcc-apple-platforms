
// Reading Mach-O files: fat files, segments, sections, symbols, the static loader.
#pragma once
#include "cpu/memory.h"

const uint32_t MH_MAGIC = 0xfeedface, MH_MAGIC_64 = 0xfeedfacf;
const uint32_t MH_EXECUTE = 2, MH_DYLIB = 6, MH_PIE = 0x200000, MH_DYLDLINK = 0x4;
const uint32_t CPU_TYPE_ARM = 12, CPU_TYPE_ARM64 = 0x0100000c, CPU_TYPE_ARM64_32 = 0x0200000c,
               CPU_TYPE_X86_64 = 0x01000007;
const uint32_t X86_THREAD_STATE64 = 4, ARM_THREAD_STATE64 = 6, CPU_SUBTYPE_ARM64E = 2,
               CPU_SUBTYPE_X86_64_H = 8;

enum LoadCommand : uint32_t {
  LC_SEGMENT = 0x1,
  LC_SYMTAB = 0x2,
  LC_THREAD = 0x4,
  LC_UNIXTHREAD = 0x5,
  LC_DYSYMTAB = 0xb,
  LC_LOAD_DYLIB = 0xc,
  LC_ID_DYLIB = 0xd,
  LC_LOAD_DYLINKER = 0xe,
  LC_SEGMENT_64 = 0x19,
  LC_UUID = 0x1b,
  LC_CODE_SIGNATURE = 0x1d,
  LC_SEGMENT_SPLIT_INFO = 0x1e,
  LC_ENCRYPTION_INFO = 0x21,
  LC_DYLD_INFO = 0x22,
  LC_VERSION_MIN_MACOSX = 0x24,
  LC_VERSION_MIN_IPHONEOS = 0x25,
  LC_FUNCTION_STARTS = 0x26,
  LC_DYLD_ENVIRONMENT = 0x27,
  LC_DATA_IN_CODE = 0x29,
  LC_SOURCE_VERSION = 0x2a,
  LC_DYLIB_CODE_SIGN_DRS = 0x2b,
  LC_ENCRYPTION_INFO_64 = 0x2c,
  LC_LINKER_OPTION = 0x2d,
  LC_LINKER_OPTIMIZATION_HINT = 0x2e,
  LC_VERSION_MIN_TVOS = 0x2f,
  LC_VERSION_MIN_WATCHOS = 0x30,
  LC_NOTE = 0x31,
  LC_SUB_FRAMEWORK = 0x12,
  LC_SUB_UMBRELLA = 0x13,
  LC_SUB_CLIENT = 0x14,
  LC_SUB_LIBRARY = 0x15,
  LC_BUILD_VERSION = 0x32,
  LC_LOAD_WEAK_DYLIB = 0x80000018,
  LC_RPATH = 0x8000001c,
  LC_REEXPORT_DYLIB = 0x8000001f,
  LC_DYLD_INFO_ONLY = 0x80000022,
  LC_LOAD_UPWARD_DYLIB = 0x80000023,
  LC_MAIN = 0x80000028,
  LC_DYLD_EXPORTS_TRIE = 0x80000033,
  LC_DYLD_CHAINED_FIXUPS = 0x80000034,
};

enum SectionType {
  S_THREAD_LOCAL_REGULAR = 0x11,
  S_THREAD_LOCAL_ZEROFILL = 0x12,
  S_THREAD_LOCAL_VARIABLES = 0x13
};

Fail unsupportedCmd(const std::string& path, uint32_t cmd);
bool isHarmlessCmd(uint32_t cmd);      // load commands of a static image that need no work
bool isDylibHarmlessCmd(uint32_t cmd); // the same for a dylib

struct Section {
  std::string name;
  uint64_t addr, size;
  int type;
  int align; // log2
};

struct SegInfo {
  std::string name;
  uint64_t vmaddr, vmsize;
  std::vector<Section> secs;
};

struct TlsRange {
  uint64_t vars_lo, vars_hi, lo, init, total, align;
};

// The bytes of the image of PATH. A fat file gives its x86_64 slice if X86 is set, its arm64 slice
// if ARM64 is set, else its 32-bit slice (WANT is the preferred ARM subtype). Empty if the file has
// no suitable slice.
Bytes readImage(const std::string& path, int want, bool arm64, bool x86 = false);
// The slice NAME (armv7, arm64, x86_64h, ...) of PATH; fails if the file has none.
Bytes readArchImage(const std::string& path, const std::string& name);
const char* archCpuModel(const std::string& name); // nullptr if NAME is no architecture
std::string imageArchs(const std::string& path);   // "armv7, arm64", for messages
// The slice of the dylib PATH for a program of CPU type CPU and subtype SUB, as dyld picks it: the
// CPU type of the program, and for 32-bit ARM the best subtype that the processor (subtype WANT)
// runs. A thin file is returned as it is; fails if a fat file has no such slice.
Bytes readDylibImage(const std::string& path, uint32_t cpu, uint32_t sub, int want);
bool imageIs64(const Bytes& d);  // thin arm64
bool imageIsX86(const Bytes& d); // thin x86_64
bool imageIsA32(const Bytes& d); // thin arm64_32
bool isDynamic(const Bytes& d);

// The processor name for the program PATH (the CPU subtype of a thin file): "max" for arm64, else
// a7, a8... With NATIVE, a universal binary gets the processor of the host, so that its slice runs.
std::string defaultCpu(const std::string& path, bool native = false);

std::vector<SegInfo> machoSegments(const Bytes& d);
SymMap machoSymbols(const Bytes& d); // external defined symbols, 64 bit or arm64_32
SymMap machoSymbols32(const Bytes& d, bool thumb = true); // 32-bit image (bit 0 set for Thumb)
bool tlsRange(const Bytes& d, TlsRange& out);

// directory in build/macho-runtime/ of the C library image for the platform of the 64-bit program D
// (its LC_BUILD_VERSION).
std::string systemDir64(const Bytes& d, const std::string& arch);

// Reads of PATH use the descriptor FD instead of opening the file. Needed for a program that the
// kernel opened for us (binfmt_misc flag O) and that the user may execute but not read.
void useOpenedProgram(const std::string& path, int fd);
// A universal or thin file at PATH has a slice that the host runs natively (Linux only).
bool hasHostSlice(const std::string& path);

extern std::string g_emu_dir; // the macho-emu directory
extern std::string g_rt_dir;  // its build/macho-runtime/

// Map a static image and return its entry point. BITS is 32 or 64.
uint64_t loadMacho(Memory& mem, const Bytes& d, const std::string& path, int bits);
uint64_t loadImage(Memory& mem, const Bytes& d, const std::string& path);

// Advance once per command, even when the caller ignores its payload.
class LoadCommands {
  const Bytes& data;
  uint64_t nextOffset;
  uint32_t remaining;

public:
  LoadCommands(const Bytes& data, uint64_t headerSize)
      : data(data), nextOffset(headerSize), remaining(get<uint32_t>(data, 16)) {}

  bool next(uint32_t& type, uint64_t& offset) {
    if (!remaining) {
      return false;
    }

    offset = nextOffset;
    type = get<uint32_t>(data, offset);
    nextOffset += get<uint32_t>(data, offset + 4);
    --remaining;
    return true;
  }
};

int segmentProtection(int initprot);
