// macOS and Mac Catalyst x86_64: the headers of the SDK give these functions another name ($INODE64: the struct stat
// and struct dirent with 64-bit inode numbers). stat, lstat, fstat and fstatat get it from the headers
// where the C library defines them; these are the functions that it defines without the headers.
// The names are those of the SDK headers (grep '__DARWIN_INODE64' sys/cdefs.h dirent.h sys/mount.h). A function
// of the same name with the suffix calls the one without it (an assembler alias of an undefined symbol, as an
// earlier version had it, linked to a wrong address in static programs).
#define ALIAS(ret, name, params, args)                       \
  extern ret name params;                                    \
  ret name##_inode64 params __asm("_" #name "$INODE64");     \
  ret name##_inode64 params {                                \
    return name args;                                        \
  }
#define ALIAS_VOID(name, params, args)                       \
  extern void name params;                                   \
  void name##_inode64 params __asm("_" #name "$INODE64");    \
  void name##_inode64 params {                               \
    name args;                                               \
  }

ALIAS(void*, opendir, (const char* p), (p))
ALIAS(void*, fdopendir, (int fd), (fd))
ALIAS(void*, readdir, (void* d), (d))
ALIAS(int, readdir_r, (void* d, void* e, void** r), (d, e, r))
ALIAS_VOID(rewinddir, (void* d), (d))
ALIAS_VOID(seekdir, (void* d, long i), (d, i))
ALIAS(long, telldir, (void* d), (d))
ALIAS(int, statfs, (const char* p, void* b), (p, b))
