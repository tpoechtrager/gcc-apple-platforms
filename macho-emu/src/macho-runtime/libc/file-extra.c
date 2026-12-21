
/* Marshal fixed-width arguments so each target uses its own C ABI. */
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
extern int emu_file_extra(int64_t*);

static ssize_t call(int op, int fd, const void* buf, size_t count, off_t offset) {
  int64_t req[] = {op, fd, (uintptr_t)buf, count, offset, 0};
  int e = emu_file_extra(req);

  if (e) {
    errno = e;
    return -1;
  }

  return req[5];
}

ssize_t pread(int fd, void* buf, size_t count, off_t offset) {
  return call(0, fd, buf, count, offset);
}

ssize_t pwrite(int fd, const void* buf, size_t count, off_t offset) {
  return call(1, fd, buf, count, offset);
}

int ftruncate(int fd, off_t length) {
  return call(2, fd, 0, 0, length);
}

int rename(const char* old, const char* new) {
  return call(3, 0, old, (uintptr_t)new, 0);
}

int mkdir(const char* path, mode_t mode) {
  return call(9, 0, path, 0, mode);
}

int chdir(const char* path) {
  return call(11, 0, path, 0, 0);
}

int symlink(const char* target, const char* linkpath) {
  return call(13, 0, target, (uintptr_t)linkpath, 0);
}

int link(const char* existing, const char* path) {
  return call(15, 0, existing, (uintptr_t)path, 0);
}

ssize_t readlink(const char* path, char* buf, size_t size) {
  return call(14, 0, path, (uintptr_t)buf, (off_t)size);
}

int rmdir(const char* path) {
  return call(8, 0, path, 0, 0);
}

/* The name comes from arc4random, and a name that exists is tried again. */
int mkstemp(char* tmpl) {
  static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  size_t len = strlen(tmpl);
  char* x = tmpl + len - 6;
  int i, k;

  if (len < 6 || strcmp(x, "XXXXXX")) {
    errno = EINVAL;
    return -1;
  }

  for (i = 0; i < 100; i++) {
    int fd;

    for (k = 0; k < 6; k++)
      x[k] = chars[arc4random() % 62];

    fd = open(tmpl, O_RDWR | O_CREAT | O_EXCL, 0600);

    if (fd >= 0 || errno != EEXIST)
      return fd;
  }

  return -1;
}

/* Bytes of memory that the host has available (for host_statistics64 in mach.c). */
long long emu_mem_available(void) {
  int64_t req[] = {10, 0, 0, 0, 0, 0};

  return emu_file_extra(req) ? 0 : req[5]; /* ssize_t of call() has 32 bits on ARM */
}

/* ---- directories: the host lists the entries of a directory descriptor, and the guest keeps the list ----
   The host packs each entry as: u64 inode, u32 record length, u16 name length, u8 type, 1 byte of padding,
   the name and a NUL, padded to 8 bytes. The functions are defined without the headers of the SDK for the DIR
   functions (which rename them for x86_64): macos-x86_64.c gives the $INODE64 names. */
#include <sys/dirent.h>
#include <stddef.h>

/* The first member is the descriptor, as in the DIR of the SDK (its dirfd macro reads it). */
struct emu_dir {
  int fd;
  size_t loc, size; /* the position in buf and the bytes of buf */
  char* buf;
  long index;       /* the number of entries read */
  struct dirent ent;
};

static int dir_load(struct emu_dir* d) {
  size_t cap = d->buf ? d->size + 4096 : 8192;

  for (;;) {
    char* b = realloc(d->buf, cap);

    if (!b) {
      errno = ENOMEM;
      return -1;
    }

    d->buf = b;
    int64_t req[] = {12, d->fd, (uintptr_t)b, (int64_t)cap, 0, 0};
    int e = emu_file_extra(req);

    if (e) {
      errno = e;
      return -1;
    }

    if ((size_t)req[5] <= cap) {
      d->size = (size_t)req[5];
      d->loc = 0;
      d->index = 0;
      return 0;
    }

    cap = (size_t)req[5] + 1024;
  }
}

void* fdopendir(int fd) {
  struct emu_dir* d = calloc(1, sizeof *d);

  if (!d) {
    errno = ENOMEM;
    return 0;
  }

  d->fd = fd;

  if (dir_load(d)) {
    free(d->buf);
    free(d);
    return 0;
  }

  return d;
}

void* opendir(const char* path) {
  int fd = open(path, O_RDONLY);

  if (fd < 0)
    return 0;
  struct emu_dir* d = fdopendir(fd);

  if (!d)
    close(fd);
  return d;
}

int dirfd(void* dir) {
  struct emu_dir* d = dir;

  if (!d || d->fd < 0) {
    errno = EINVAL;
    return -1;
  }

  return d->fd;
}

int closedir(void* dir) {
  struct emu_dir* d = dir;
  int r;

  if (!d) {
    errno = EINVAL;
    return -1;
  }

  r = close(d->fd);
  free(d->buf);
  free(d);
  return r;
}

void rewinddir(void* dir) {
  struct emu_dir* d = dir;

  if (d)
    dir_load(d);
}

static void dir_fill(struct emu_dir* d, struct dirent* e) {
  const char* rec = d->buf + d->loc;
  uint32_t reclen;
  uint16_t namlen;
  uint64_t ino;
  size_t room = sizeof e->d_name - 1;

  memcpy(&ino, rec, 8);
  memcpy(&reclen, rec + 8, 4);
  memcpy(&namlen, rec + 12, 2);
  memset(e, 0, sizeof *e);
  e->d_ino = ino;
  e->d_type = (unsigned char)rec[14];
  e->d_namlen = namlen < room ? namlen : room;
  memcpy(e->d_name, rec + 16, e->d_namlen);
  e->d_reclen = (unsigned short)(offsetof(struct dirent, d_name) + ((e->d_namlen + 1 + 3) & ~3u));
#if __DARWIN_64_BIT_INO_T
  e->d_seekoff = (uint64_t)d->index + 1;
#endif
  d->loc += reclen;
  d->index++;
}

struct dirent* readdir(void* dir) {
  struct emu_dir* d = dir;

  if (!d) {
    errno = EBADF;
    return 0;
  }

  if (d->loc >= d->size)
    return 0;
  dir_fill(d, &d->ent);
  return &d->ent;
}

int readdir_r(void* dir, struct dirent* entry, struct dirent** result) {
  struct emu_dir* d = dir;

  if (!d) {
    *result = 0;
    return EBADF;
  }

  if (d->loc >= d->size) {
    *result = 0;
    return 0;
  }

  dir_fill(d, entry);
  *result = entry;
  return 0;
}

long telldir(void* dir) {
  struct emu_dir* d = dir;

  return d ? d->index : -1;
}

void seekdir(void* dir, long index) {
  struct emu_dir* d = dir;
  uint32_t reclen;

  if (!d || index < 0)
    return;
  d->loc = 0;
  d->index = 0;

  while (d->index < index && d->loc < d->size) {
    memcpy(&reclen, d->buf + d->loc + 8, 4);
    d->loc += reclen;
    d->index++;
  }
}
