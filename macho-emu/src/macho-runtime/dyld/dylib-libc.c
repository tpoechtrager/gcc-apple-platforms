/* What dylibs of GCC's runtime (libstdc++) import from libSystem and the C library of the emulator did not
   have. Small and honest: where the emulator has no directory or file system calls, the function fails with ENOSYS. */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <setjmp.h>

#ifndef AT_FDCWD /* iOS SDKs before 8 do not have them */
#define AT_FDCWD -2
#define AT_REMOVEDIR 0x80
#endif

extern int emu_file_extra(int64_t*);

static int extra(int op, int fd, const void* buf, uint64_t count, int64_t offset) {
  int64_t req[] = {op, fd, (int64_t)(uintptr_t)buf, (int64_t)count, offset, 0};
  int e = emu_file_extra(req);

  if (e) {
    errno = e;
    return -1;
  }

  return 0;
}

/* A path relative to a directory descriptor needs the path of the descriptor, which the emulator does not keep:
   only the working directory and absolute paths work. */
static int dirpath(int fd, const char* path) {
  if (path && (path[0] == '/' || fd == AT_FDCWD))
    return 0;
  errno = ENOSYS;
  return -1;
}

int chmod(const char* path, mode_t mode) {
  return extra(4, 0, path, 0, mode);
}

int fchmod(int fd, mode_t mode) {
  return extra(5, fd, 0, 0, mode);
}

int fchmodat(int fd, const char* path, mode_t mode, int flag) {
  (void)flag;
  return dirpath(fd, path) ? -1 : chmod(path, mode);
}

int truncate(const char* path, off_t length) {
  return extra(6, 0, path, 0, length);
}

/* Times in nanoseconds for the loader; -1 is "now", -2 leaves the time as it is. UTIME_NOW and UTIME_OMIT
   of Darwin (sys/stat.h) are -1 and -2; old SDKs such as iPhoneOS 4.2 do not define them. */
static int64_t ns(const struct timespec* t) {
  if (!t)
    return -1;
  if (t->tv_nsec == -1) /* UTIME_NOW */
    return -1;
  if (t->tv_nsec == -2) /* UTIME_OMIT */
    return -2;

  return (int64_t)t->tv_sec * 1000000000 + t->tv_nsec;
}

int utimensat(int fd, const char* path, const struct timespec times[2], int flag) {
  (void)flag;

  if (dirpath(fd, path))
    return -1;
  return extra(7, 0, path, ns(times ? times : 0), times ? ns(times + 1) : -1);
}

int openat(int fd, const char* path, int flags, ...) {
  mode_t mode = 0;

  if (flags & O_CREAT) {
    __builtin_va_list ap;
    __builtin_va_start(ap, flags);
    mode = __builtin_va_arg(ap, int);
    __builtin_va_end(ap);
  }

  return dirpath(fd, path) ? -1 : open(path, flags, mode);
}

int unlinkat(int fd, const char* path, int flag) {
  if (dirpath(fd, path))
    return -1;

  return flag & AT_REMOVEDIR ? extra(8, 0, path, 0, 0) : unlink(path);
}

/* The emulator has no directory reading (opendir fails with ENOSYS): there is no DIR to ask. */
int dirfd(void* dir) {
  (void)dir;
  errno = ENOTSUP;
  return -1;
}

void* fdopendir(int fd) {
  (void)fd;
  errno = ENOSYS;
  return 0;
}

int statvfs(const char* path, void* buf) {
  (void)path;
  (void)buf;
  errno = ENOSYS;
  return -1;
}

long pathconf(const char* path, int name) {
  (void)path;

  switch (name) {
    case 1:
      return 32767; /* _PC_LINK_MAX */
    case 4:
      return 255; /* _PC_NAME_MAX */
    case 5:
      return 1024; /* _PC_PATH_MAX */
    case 6:
      return 512; /* _PC_PIPE_BUF */
    case 7:
      return 1; /* _PC_CHOWN_RESTRICTED */
    case 8:
      return 1; /* _PC_NO_TRUNC */
  }

  errno = EINVAL;
  return -1;
}

/* One guest thread, which never yields to another one. */

/* Only the number of processors is known: one (hw.ncpu, hw.availcpu). */
int sysctl(int* name, unsigned namelen, void* oldp, size_t* oldlenp, void* newp, size_t newlen) {
  (void)newp;
  (void)newlen;

  if (namelen == 2 && name[0] == 6 && (name[1] == 3 || name[1] == 25) && oldp && oldlenp &&
      *oldlenp >= sizeof(int)) {
    *(int*)oldp = 1;
    *oldlenp = sizeof(int);
    return 0;
  }

  errno = ENOSYS;
  return -1;
}

/* frexp: x = m * 2^e with 0.5 <= |m| < 1. long double is double on these targets. */
double frexp(double x, int* e) {
  union {
    double d;
    uint64_t u;
  } v = {x};

  int ex = (int)((v.u >> 52) & 0x7ff);
  *e = 0;
  if (ex == 0x7ff || x == 0)
    return x;
  if (ex == 0) {
    v.d = x * 18014398509481984.0; /* 2^54 */
    ex = (int)((v.u >> 52) & 0x7ff) - 54;
  }
  *e = ex - 1022;
  v.u = (v.u & ~(0x7ffULL << 52)) | (1022ULL << 52);
  return v.d;
}

float frexpf(float x, int* e) {
  union {
    float f;
    uint32_t u;
  } v = {x};

  int ex = (int)((v.u >> 23) & 0xff);
  *e = 0;
  if (ex == 0xff || x == 0)
    return x;
  if (ex == 0) {
    v.f = x * 16777216.0f; /* 2^24 */
    ex = (int)((v.u >> 23) & 0xff) - 24;
  }
  *e = ex - 126;
  v.u = (v.u & ~(0xffu << 23)) | (126u << 23);
  return v.f;
}

long double frexpl(long double x, int* e) {
  return frexp((double)x, e);
}

/* One thread: nothing to wait for. */

struct emu_utimbuf {
  long actime, modtime;
};

int utime(const char* path, const struct emu_utimbuf* t) {
  return extra(7, 0, path, t ? (int64_t)t->actime * 1000000000 : -1,
               t ? (int64_t)t->modtime * 1000000000 : -1);
}

#if defined(__arm__) && __ARM_ARCH >= 7
/* The 8-byte atomic of libgcc, as the emulator runs one thread: a plain load (armv6 has it in armv6-clang.c). */
unsigned long long __atomic_load_8(const volatile void* p, int order) {
  (void)order;
  return *(const volatile unsigned long long*)p;
}
#endif

/* Threads: macho-runtime/libc/pthread-stubs.c. */
uid_t getuid(void);

uid_t geteuid(void) {
  return 501;
}

gid_t getgid(void) {
  return 20;
}

gid_t getegid(void) {
  return 20;
}

int getloadavg(double* l, int n) {
  (void)l;
  (void)n;
  return -1;
}

int strncasecmp(const char* a, const char* b, size_t n) {
  for (; n; n--, a++, b++) {
    int x = *a, y = *b;

    if (x >= 'A' && x <= 'Z')
      x += 32;
    if (y >= 'A' && y <= 'Z')
      y += 32;
    if (x != y)
      return x - y;
    if (!x)
      break;
  }

  return 0;
}

extern char** environ;

char*** _NSGetEnviron(void) {
  return &environ;
}

int mprotect(void* a, size_t n, int prot) {
  (void)a;
  (void)n;
  (void)prot;
  return 0;
} /* no-op: protections are not enforced */
