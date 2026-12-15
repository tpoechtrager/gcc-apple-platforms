
// Selected LLVM Support services. Process calls live in clang-process.c.
#include <sys/resource.h>
#include <sys/utsname.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <fcntl.h>

void _Exit(int status) {
  _exit(status);
}

char* strdup(const char* s) {
  size_t n = strlen(s) + 1;
  char* p = malloc(n);
  return p ? memcpy(p, s, n) : NULL;
}

double log2(double x) {
  return log(x) * 1.4426950408889634;
}

double log10(double x) {
  return log(x) * 0.4342944819032518;
}

double modf(double x, double* i) {
  *i = trunc(x);
  return *i == x ? copysign(0., x) : x - *i;
}

int getrlimit(int what, struct rlimit* r) {
  r->rlim_cur = r->rlim_max = what == RLIMIT_STACK    ? 4 * 1024 * 1024
                              : what == RLIMIT_CORE   ? 0
                              : what == RLIMIT_NOFILE ? 1024
                                                      : RLIM_INFINITY;

  return 0;
}

int setrlimit(int what, const struct rlimit* r) {
  struct rlimit old;
  getrlimit(what, &old);

  if (r->rlim_cur == old.rlim_cur && r->rlim_max == old.rlim_max)
    return 0;
  errno = EPERM;
  return -1;
}

int getrusage(int who, struct rusage* r) {
  (void)who;
  memset(r, 0, sizeof *r);
  return 0;
}

/* Mac Catalyst programs import it; LLVM's timer then reports 0. */
int proc_pid_rusage(int pid, int flavor, void* buffer) {
  (void)pid;
  (void)flavor;
  (void)buffer;
  errno = ENOSYS;
  return -1;
}

int gethostname(char* p, size_t n) {
  if (n < sizeof "localhost") {
    errno = ENAMETOOLONG;
    return -1;
  }

  memcpy(p, "localhost", sizeof "localhost");
  return 0;
}

int uname(struct utsname* s) {
  memset(s, 0, sizeof *s);
  strcpy(s->sysname, "Darwin");
  strcpy(s->nodename, "localhost");
  strcpy(s->release, "23.0.0");
#if defined(__arm64_32__)
  strcpy(s->machine, "arm64_32");
#elif defined(__aarch64__)
  strcpy(s->machine, "arm64");
#elif defined(__x86_64__)
  strcpy(s->machine, "x86_64");
#else
  strcpy(s->machine, "arm");
#endif
  return 0;
}

uid_t getuid(void) {
  return 501;
}

unsigned alarm(unsigned n) {
  (void)n;
  return 0;
}

char* strsignal(int n) {
  (void)n;
  return "signal";
}

int backtrace(void** p, int n) {
  (void)p;
  (void)n;
  return 0;
}

int dlclose(void* handle) {
  (void)handle;
  return 0;
}

char* dlerror(void) {
  return "dynamic loading unavailable";
}

int task_get_exception_ports(void) {
  return 5;
}

int task_set_exception_ports(void) {
  return 5;
}

#include <stdarg.h>
#include <stdint.h>
#include <sys/mman.h>
extern int emu_info(uintptr_t, void*, unsigned);

int fcntl(int fd, int cmd, ...) {
  if (cmd == F_GETPATH) {
    va_list ap;
    va_start(ap, cmd);
    char* path = va_arg(ap, char*);
    va_end(ap);
    int err = emu_info(fd, path, 8);

    if (!err)
      return 0;
    errno = err;
    return -1;
  }

  if (cmd == F_SETFD || cmd == F_GETFD)
    return 0;
  errno = EINVAL;
  return -1;
}

int posix_madvise(void* p, size_t n, int advice) {
  (void)p;
  (void)n;
  (void)advice;
  return 0;
}
