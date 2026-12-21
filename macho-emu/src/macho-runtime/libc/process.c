
// Process services supplied by the emulator. Pointers in this private ABI are
// widened to 64 bits, even for the 32-bit guests.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/resource.h>

struct action {
  uint32_t kind, fd, arg, mode;
  uint64_t path;
};

struct actions {
  unsigned count;
  struct action* items;
};

struct request {
  uint64_t path, argv, envp, actions, pid_out;
  uint32_t count, flags;
};

extern int emu_spawn(const struct request*);
extern int emu_wait(int, int*, int);
#define PTR(p) ((uint64_t)(uintptr_t)(p))

int posix_spawn_file_actions_init(void** p) {
  struct actions* a = calloc(1, sizeof(*a));

  if (!a)
    return ENOMEM;
  *p = a;
  return 0;
}

int posix_spawn_file_actions_destroy(void** p) {
  if (!p || !*p)
    return EINVAL;
  struct actions* a = *p;

  for (unsigned i = 0; i < a->count; ++i)
    if (a->items[i].kind == 2)
      free((void*)(uintptr_t)a->items[i].path);
  free(a->items);
  free(a);
  *p = NULL;
  return 0;
}

static int append(void** p, struct action item) {
  if (!p || !*p)
    return EINVAL;
  struct actions* a = *p;

  if (a->count >= 4096)
    return ENOMEM;
  struct action* v = realloc(a->items, (a->count + 1) * sizeof(*v));

  if (!v)
    return ENOMEM;
  a->items = v;
  v[a->count++] = item;
  return 0;
}

int posix_spawn_file_actions_adddup2(void** p, int fd, int to) {
  if (fd < 0 || to < 0)
    return EBADF;
  struct action a = {1, (uint32_t)fd, (uint32_t)to, 0, 0};
  return append(p, a);
}

int posix_spawn_file_actions_addclose(void** p, int fd) {
  if (fd < 0)
    return EBADF;
  struct action a = {3, (uint32_t)fd, 0, 0, 0};
  return append(p, a);
}

int posix_spawn_file_actions_addopen(void** p, int fd, const char* path, int flags, mode_t mode) {
  if (fd < 0)
    return EBADF;
  if (!path)
    return EINVAL;
  char* copy = strdup(path);

  if (!copy)
    return ENOMEM;
  struct action a = {2, (uint32_t)fd, (uint32_t)flags, (uint32_t)mode, PTR(copy)};
  int result = append(p, a);

  if (result)
    free(copy);
  return result;
}

#define SPAWN_CLOEXEC_DEFAULT 0x4000

int posix_spawnattr_init(void** p) {
  short* flags = calloc(1, sizeof(*flags));

  if (!flags)
    return ENOMEM;
  *p = flags;
  return 0;
}

int posix_spawnattr_destroy(void** p) {
  if (!p || !*p)
    return EINVAL;
  free(*p);
  *p = NULL;
  return 0;
}

int posix_spawnattr_setflags(void** p, short flags) {
  if (!p || !*p)
    return EINVAL;
  *(short*)*p = flags;
  return 0;
}

int posix_spawnattr_getflags(void* const* p, short* flags) {
  if (!p || !*p)
    return EINVAL;
  *flags = *(short*)*p;
  return 0;
}

// The x86_64 clang of the Command Line Tools 26.3 sets POSIX_SPAWN_CLOEXEC_DEFAULT. It is accepted but not
// applied: the child inherits the descriptors without close-on-exec, as with Linux's posix_spawn.
static int spawn(int* pid, const char* path, void* const* file_actions, void* const* attr,
                 char* const argv[], char* const envp[], int flags) {
  if (!path || !argv)
    return EINVAL;
  if (attr && *attr && (*(short*)*attr & ~SPAWN_CLOEXEC_DEFAULT))
    return ENOTSUP;
  struct actions* a = file_actions ? *file_actions : NULL;
  struct request r = {PTR(path), PTR(argv),        PTR(envp),      PTR(a ? a->items : NULL),
                      PTR(pid),  a ? a->count : 0, (uint32_t)flags};

  return emu_spawn(&r);
}

int posix_spawn(int* pid, const char* path, void* const* actions, void* const* attr,
                char* const argv[], char* const envp[]) {
  return spawn(pid, path, actions, attr, argv, envp, 0);
}

int posix_spawnp(int* pid, const char* path, void* const* actions, void* const* attr,
                 char* const argv[], char* const envp[]) {
  return spawn(pid, path, actions, attr, argv, envp, 1);
}

pid_t wait4(pid_t pid, int* status, int options, struct rusage* usage) {
  int r = emu_wait(pid, status, options);

  if (r < 0) {
    errno = -r;
    return -1;
  }

  /* The loader does not yet report resource usage. */
  if (usage && r > 0)
    memset(usage, 0, sizeof(*usage));

  return r;
}

pid_t waitpid(pid_t pid, int* status, int options) {
  return wait4(pid, status, options, NULL);
}

extern int emu_fork(void);
extern int emu_execve(const char*, char* const[], char* const[]);
extern char** environ;

pid_t fork(void) {
  int r = emu_fork();

  if (r < 0) {
    errno = -r;
    return -1;
  }

  return r;
}

int execve(const char* path, char* const argv[], char* const envp[]) {
  int r = emu_execve(path, argv, envp);
  errno = r < 0 ? -r : EIO;
  return -1;
}

int execv(const char* path, char* const argv[]) {
  return execve(path, argv, environ);
}

pid_t wait(int* status) {
  return waitpid(-1, status, 0);
}

extern int emu_dup2(int, int);

int dup2(int from, int to) {
  int r = emu_dup2(from, to);

  if (r < 0) {
    errno = -r;
    return -1;
  }

  return r;
}

extern int emu_pipe(int*);

int pipe(int fds[2]) {
  int r = emu_pipe(fds);

  if (r < 0) {
    errno = -r;
    return -1;
  }

  return 0;
}

/* PATH search over execve with the current environ (not the original environment: setenv must count).
   ENOENT and ENOTDIR go on to the next directory, EACCES is remembered. */
int execvp(const char* file, char* const argv[]) {
  const char* path;
  int eacces = 0;
  char buf[1024];

  if (!*file) {
    errno = ENOENT;
    return -1;
  }

  if (strchr(file, '/'))
    return execve(file, argv, environ);

  path = getenv("PATH");

  if (!path)
    path = "/usr/bin:/bin";

  for (;;) {
    const char* end = strchr(path, ':');
    size_t dir = end ? (size_t)(end - path) : strlen(path), flen = strlen(file);

    if (dir + flen + 2 <= sizeof(buf)) {
      if (dir) {
        memcpy(buf, path, dir);
        buf[dir] = '/';
        memcpy(buf + dir + 1, file, flen + 1);
      } else {
        memcpy(buf, file, flen + 1); /* an empty entry is the current directory */
      }

      execve(buf, argv, environ);

      if (errno == EACCES)
        eacces = 1;
      else if (errno != ENOENT && errno != ENOTDIR)
        return -1;
    }

    if (!end)
      break;

    path = end + 1;
  }

  errno = eacces ? EACCES : ENOENT;
  return -1;
}
