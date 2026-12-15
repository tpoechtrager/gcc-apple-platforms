
// Single-threaded signal state. No delivery or switching to the alternate stack.
#include <signal.h>
#include <errno.h>
#include <sys/mman.h>
#include <stdint.h>
#include <string.h>
#include <sys/syslimits.h>

static struct sigaction actions[NSIG];
static stack_t alt;
static sigset_t mask;

int sigaction(int n, const struct sigaction* a, struct sigaction* old) {
  if (n <= 0 || n >= NSIG) {
    errno = EINVAL;
    return -1;
  }

  struct sigaction prev = actions[n];
  if (a)
    actions[n] = *a;
  if (old)
    *old = prev;
  return 0;
}

int sigaltstack(const stack_t* s, stack_t* old) {
  stack_t prev = alt;

  if (s)
    alt = *s;
  if (old)
    *old = prev;
  return 0;
}

int sigprocmask(int how, const sigset_t* s, sigset_t* old) {
  sigset_t prev = mask;

  if (s) {
    if (how == SIG_BLOCK)
      mask |= *s;
    else if (how == SIG_UNBLOCK)
      mask &= ~*s;
    else if (how == SIG_SETMASK)
      mask = *s;
    else {
      errno = EINVAL;
      return -1;
    }
  }

  if (old)
    *old = prev;
  return 0;
}

// Mappings live until the process exits, like the rest of the emulator heap.
int munmap(void* p, size_t n) {
  (void)p;
  (void)n;
  return 0;
}

extern int emu_info(uintptr_t, void*, unsigned);

int _NSGetExecutablePath(char* buf, uint32_t* size) {
  char path[PATH_MAX];

  if (emu_info(0, path, 7))
    return -1;
  size_t need = strlen(path) + 1;

  if (*size < need || !buf) {
    *size = need;
    return -1;
  }

  memcpy(buf, path, need);
  return 0;
}
