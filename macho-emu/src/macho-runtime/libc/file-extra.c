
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
