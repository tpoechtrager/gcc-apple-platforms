
// The loader supplies fixed-width values. Use the target headers for struct stat.
#include <sys/stat.h>
#include <sys/mman.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/syslimits.h>

extern int emu_info(uintptr_t, void*, unsigned);
extern void* emu_map(void*, size_t, int, int, int, off_t);
extern int emu_munmap(void*, size_t);
extern int emu_madvise(void*, size_t, int);

static int check(int e) {
  if (!e)
    return 0;
  errno = e;
  return -1;
}

static int info(uintptr_t key, struct stat* s, unsigned op) {
  int64_t v[10];

  if (check(emu_info(key, v, op)))
    return -1;
  memset(s, 0, sizeof *s);
  s->st_dev = v[0];
  s->st_ino = v[1];
  s->st_mode = v[2];
  s->st_nlink = v[3];
  s->st_uid = v[4];
  s->st_gid = v[5];
  s->st_size = v[6];
  s->st_atimespec.tv_sec = v[7];
  s->st_mtimespec.tv_sec = v[8];
  s->st_ctimespec.tv_sec = v[9];
  s->st_blksize = 4096;
  s->st_blocks = (v[6] + 511) / 512;
  return 0;
}

int stat(const char* p, struct stat* s) {
  return info((uintptr_t)p, s, 0);
}

int lstat(const char* p, struct stat* s) {
  return info((uintptr_t)p, s, 1);
}

int fstat(int fd, struct stat* s) {
  return info(fd, s, 2);
}

/* Only relative to the current directory (or with an absolute path): the loader has no directory descriptors. */
#include <fcntl.h>
/* The iPhoneOS 4.2 SDK (armv6) predates the *at functions; values from later SDKs. */
#ifndef AT_FDCWD
#define AT_FDCWD -2
#endif
#ifndef AT_SYMLINK_NOFOLLOW
#define AT_SYMLINK_NOFOLLOW 0x0020
#endif
int fstatat(int fd, const char* p, struct stat* s, int flag) {
  if (fd != AT_FDCWD && p[0] != '/') {
    errno = ENOTSUP;
    return -1;
  }

  return info((uintptr_t)p, s, (flag & AT_SYMLINK_NOFOLLOW) != 0);
}

int access(const char* p, int mode) {
  return check(emu_info((uintptr_t)p, (void*)(uintptr_t)mode, 3));
}

static char* path(const char* p, char* out, size_t size) {
  char buf[PATH_MAX];

  if (check(emu_info((uintptr_t)p, buf, p ? 4 : 5)))
    return NULL;
  size_t need = strlen(buf) + 1;

  if (!out && !size)
    size = need;
  if (size < need) {
    errno = ERANGE;
    return NULL;
  }

  if (!out)
    out = malloc(size);
  return out ? memcpy(out, buf, need) : NULL;
}

char* realpath(const char* p, char* out) {
  return path(p, out, PATH_MAX);
}

char* getcwd(char* out, size_t size) {
  return path(NULL, out, size);
}

void* mmap(void* addr, size_t len, int prot, int flags, int fd, off_t offset) {
  void* mem = emu_map(addr, len, prot, flags, fd, offset);

  if (mem == MAP_FAILED) {
    errno = ENOMEM;
    return mem;
  }

  if (!(flags & MAP_ANON)) {
    int64_t req[] = {fd, offset, len};

    if (check(emu_info((uintptr_t)req, mem, 6)))
      return MAP_FAILED;
  }

  return mem;
}

int munmap(void* p, size_t n) {
  if (emu_munmap(p, n)) {
    errno = EINVAL;
    return -1;
  }

  return 0;
}

/* MADV_DONTNEED, MADV_FREE and MADV_FREE_REUSABLE free the pages: the range reads zeros afterwards. */
int madvise(void* p, size_t n, int advice) {
  if (emu_madvise(p, n, advice)) {
    errno = EINVAL;
    return -1;
  }

  return 0;
}

#include <stdarg.h>
#include <fcntl.h>
extern int emu_open(const char*, int, int);

int open(const char* path, int flags, ...) {
  int mode = 0;

  if (flags & O_CREAT) {
    va_list ap;
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
  }

  int fd = emu_open(path, flags, mode);
  if (fd >= 0)
    return fd;
  errno = -fd;
  return -1;
}
