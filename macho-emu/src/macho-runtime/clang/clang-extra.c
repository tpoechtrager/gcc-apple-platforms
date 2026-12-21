/* Thread, process and file services that the Clang binaries link with
   LLVM_ENABLE_THREADS. The guest runs as one thread and does not own its
   files' metadata, so these report success without doing anything. */
#include <errno.h>
#include <stddef.h>

int pthread_getname_np(void* t, char* s, size_t n) {
  (void)t;

  if (n)
    *s = 0;
  return 0;
}

int pthread_setname_np(const char* s) {
  (void)s;
  return 0;
}

int pthread_sigmask(int how, const void* set, void* old) {
  (void)how;
  (void)set;
  (void)old;
  return 0;
}

extern unsigned long emu_tself(void); /* libc/pthread-stubs.c */

unsigned mach_thread_self(void) {
  return (unsigned)emu_tself();
}

int mach_port_deallocate(unsigned task, unsigned port) {
  (void)task;
  (void)port;
  return 0;
}

int dup(int fd) {
  (void)fd;
  errno = ENOSYS;
  return -1;
}

unsigned short umask(unsigned short mask) {
  static unsigned short cur = 022;
  unsigned short old = cur;

  cur = mask & 0777;
  return old;
}

int fchown(int fd, unsigned owner, unsigned group) {
  (void)fd;
  (void)owner;
  (void)group;
  return 0;
}

int futimens(int fd, const void* times) {
  (void)fd;
  (void)times;
  return 0;
}

/* mmap gives the guest a copy of the file, so there is nothing to write back. */
int msync(void* addr, size_t len, int flags) {
  (void)addr;
  (void)len;
  (void)flags;
  return 0;
}

int fstatfs(int fd, void* buf) {
  (void)fd;
  (void)buf;
  errno = ENOSYS;
  return -1;
}

int pthread_set_qos_class_self_np(int qos, int prio) {
  (void)qos;
  (void)prio;
  return 0;
}
