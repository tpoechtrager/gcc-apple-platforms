
/* Marshal fixed-width arguments so each target uses its own C ABI. */
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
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
