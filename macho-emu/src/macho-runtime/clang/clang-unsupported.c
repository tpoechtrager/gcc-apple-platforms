// LLVM links driver, process and directory services even for -cc1. Report
// unsupported operations to the guest.
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include <malloc/malloc.h>
#include <mach-o/loader.h>

#define UNAVAILABLE(name)                                                                          \
  int name(void) {                                                                                 \
    errno = ENOSYS;                                                                                \
    return -1;                                                                                     \
  }
UNAVAILABLE(getsid)
UNAVAILABLE(symlink)
UNAVAILABLE(getpriority)
UNAVAILABLE(setpriority)
UNAVAILABLE(copyfile)
UNAVAILABLE(statfs)
UNAVAILABLE(setsid)
UNAVAILABLE(closedir)
UNAVAILABLE(link)
UNAVAILABLE(chdir)
UNAVAILABLE(kill)
UNAVAILABLE(mkdir)
/* The emulator loads one unslid executable next to libSystem.  The loader
   publishes the executable header in emu_mod_init[4]. */
extern unsigned long emu_mod_init[5];

static const struct mach_header* main_header(void) {
  return (const struct mach_header*)emu_mod_init[4];
}

/* _dyld_image_count and the other _dyld_get_image_* functions are in dyld-images.c. */
int dladdr(const void* addr, void* out) {
  struct info {
    const char* name;
    const void* base;
    const char* sym;
    const void* symaddr;
  };
  const struct mach_header* h = main_header();
  const struct load_command* lc;
  struct info* info = (struct info*)out;
  uint32_t i;

  if (!h || !info)
    return 0;
  lc = (const struct load_command*)((const char*)h + (h->magic == MH_MAGIC_64
                                                          ? sizeof(struct mach_header_64)
                                                          : sizeof(*h)));
  for (i = 0; i < h->ncmds; ++i) {
    uint64_t base = 0, size = 0;

    if (lc->cmd == LC_SEGMENT) {
      const struct segment_command* s = (const void*)lc;
      base = s->vmaddr;
      size = strncmp(s->segname, "__PAGEZERO", 16) ? s->vmsize : 0;
    }

    if (lc->cmd == LC_SEGMENT_64) {
      const struct segment_command_64* s = (const void*)lc;
      base = s->vmaddr;
      size = strncmp(s->segname, "__PAGEZERO", 16) ? s->vmsize : 0;
    }

    if ((uintptr_t)addr >= base && (uintptr_t)addr - base < size) {
      info->name = NULL;
      info->base = h;
      info->sym = NULL;
      info->symaddr = NULL;
      return 1;
    }

    lc = (const void*)((const char*)lc + lc->cmdsize);
  }

  return 0;
}

static int name16(const char* a, const char* b) {
  return strncmp(a, b, 16) == 0;
}

uint8_t* getsectdatafromheader(const struct mach_header* h, const char* seg, const char* sec,
                               uint32_t* size) {
  const struct load_command* lc = (const void*)((const char*)h + sizeof(*h));
  uint32_t i, j;
  *size = 0;
  for (i = 0; i < h->ncmds; ++i) {
    if (lc->cmd == LC_SEGMENT) {
      const struct segment_command* s = (const void*)lc;
      const struct section* p = (const void*)(s + 1);

      if (name16(s->segname, seg))
        for (j = 0; j < s->nsects; ++j)
          if (name16(p[j].sectname, sec)) {
            *size = p[j].size;
            return (uint8_t*)(uintptr_t)p[j].addr;
          }
    }

    lc = (const void*)((const char*)lc + lc->cmdsize);
  }

  return NULL;
}

uint8_t* getsectdatafromheader_64(const struct mach_header_64* h, const char* seg, const char* sec,
                                  uint64_t* size) {
  const struct load_command* lc = (const void*)((const char*)h + sizeof(*h));
  uint32_t i, j;
  *size = 0;
  for (i = 0; i < h->ncmds; ++i) {
    if (lc->cmd == LC_SEGMENT_64) {
      const struct segment_command_64* s = (const void*)lc;
      const struct section_64* p = (const void*)(s + 1);

      if (name16(s->segname, seg))
        for (j = 0; j < s->nsects; ++j)
          if (name16(p[j].sectname, sec)) {
            *size = p[j].size;
            return (uint8_t*)(uintptr_t)p[j].addr;
          }
    }

    lc = (const void*)((const char*)lc + lc->cmdsize);
  }

  return NULL;
}

void* opendir(void) {
  errno = ENOSYS;
  return NULL;
}

void* readdir(void) {
  errno = ENOSYS;
  return NULL;
}

long readlink(void) {
  errno = ENOSYS;
  return -1;
}

size_t confstr(void) {
  errno = EINVAL;
  return 0;
}

/* pthread_create, pthread_join and pthread_detach are in dylib-libc.c. */
int getpwuid_r(unsigned id, void* pwd, char* buf, size_t n, void** out) {
  (void)id;
  (void)pwd;
  (void)buf;
  (void)n;
  *out = NULL;
  return ENOENT;
}

int getpwnam_r(const char* name, void* pwd, char* buf, size_t n, void** out) {
  (void)name;
  return getpwuid_r(0, pwd, buf, n, out);
}

malloc_zone_t* malloc_default_zone(void) {
  return NULL;
}

void malloc_zone_statistics(malloc_zone_t* zone, malloc_statistics_t* stats) {
  (void)zone;
  memset(stats, 0, sizeof *stats);
}

#if defined(__arm__)
void* dlopen(const char* path, int flags) {
  (void)path;
  (void)flags;
  return NULL;
}

void* dlsym(void* handle, const char* name) {
  (void)handle;
  (void)name;
  return NULL;
}

int isatty(int fd) {
  (void)fd;
  return 0;
}

UNAVAILABLE(sysctlbyname)

long sysconf(int n) {
  (void)n;
  return 1;
}
#endif
