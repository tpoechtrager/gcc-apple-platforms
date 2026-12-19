// pipe with fork, execve and posix_spawn. Needs the Unicorn loader (no fork in --native) and host programs.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
extern pid_t test_fork(void) __asm__("_fork");
extern int test_execve(const char *, char *const [], char *const []) __asm__("_execve");
extern int posix_spawn(pid_t *, const char *, void *const *, void *const *, char *const [], char *const []);
extern int posix_spawn_file_actions_init(void **);
extern int posix_spawn_file_actions_adddup2(void **, int, int);
extern int posix_spawn_file_actions_addclose(void **, int);
extern int posix_spawn_file_actions_destroy(void **);

// The pattern of the tools: out and err pipes, the error pipe closes on exec, the parent reads the output until
// EOF, then the error pipe (4 bytes: exec failed, EOF: exec worked).
static int run(const char *path, char *const argv[], char *out, int outsize, int *exec_errno, int *status) {
  int o[2], e[2];
  if (pipe(o) || pipe(e) || fcntl(e[1], F_SETFD, FD_CLOEXEC)) return 1;
  pid_t pid = test_fork();
  if (pid < 0) return 2;
  if (pid == 0) {
    int null = open("/dev/null", O_RDWR);
    dup2(null, 0);
    dup2(null, 2);
    dup2(o[1], 1);
    close(o[0]);
    close(o[1]);
    close(e[0]);
    close(null);
    test_execve(path, argv, environ);
    int err = errno;
    write(e[1], &err, sizeof(err));
    _exit(127);
  }
  close(o[1]);
  close(e[1]);
  int n = 0, r;
  while ((r = read(o[0], out + n, outsize - 1 - n)) > 0) n += r;
  if (r < 0) return 3;
  out[n] = 0;
  r = read(e[0], exec_errno, sizeof(int));
  if (r == 0) *exec_errno = 0;
  else if (r != sizeof(int)) return 4;
  close(o[0]);
  close(e[0]);
  if (waitpid(pid, status, 0) != pid) return 5;
  return 0;
}

int main(void) {
  char buf[64];
  int en, st, fds[2], n;
  char *echo[] = {"echo", "hello", 0};
  if (run("/bin/echo", echo, buf, sizeof(buf), &en, &st)) return 1;
  if (strcmp(buf, "hello\n") || en != 0 || !WIFEXITED(st) || WEXITSTATUS(st)) return 2;
  if (run("/no/such/program", echo, buf, sizeof(buf), &en, &st)) return 3;
  if (buf[0] || en != ENOENT || !WIFEXITED(st) || WEXITSTATUS(st) != 127) return 4;

  // parent and child of fork: EOF after the writer closes
  if (pipe(fds)) return 5;
  pid_t pid = test_fork();
  if (pid == 0) {
    close(fds[0]);
    if (write(fds[1], "abc", 3) != 3) _exit(1);
    close(fds[1]);
    _exit(0);
  }
  if (pid < 0) return 6;
  close(fds[1]);
  n = read(fds[0], buf, sizeof(buf));
  if (n != 3 || memcmp(buf, "abc", 3)) return 7;
  if (read(fds[0], buf, sizeof(buf)) != 0) return 8;
  close(fds[0]);
  if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st)) return 9;

  // posix_spawn with the write end on 1
  void *actions;
  char *args[] = {"echo", "spawn", 0};
  if (pipe(fds)) return 10;
  if (posix_spawn_file_actions_init(&actions) || posix_spawn_file_actions_adddup2(&actions, fds[1], 1) ||
      posix_spawn_file_actions_addclose(&actions, fds[1]) || posix_spawn_file_actions_addclose(&actions, fds[0]))
    return 11;
  if (posix_spawn(&pid, "/bin/echo", &actions, 0, args, environ)) return 12;
  posix_spawn_file_actions_destroy(&actions);
  close(fds[1]);
  n = read(fds[0], buf, sizeof(buf));
  if (n != 6 || memcmp(buf, "spawn\n", 6)) return 13;
  if (read(fds[0], buf, sizeof(buf)) != 0) return 14;
  close(fds[0]);
  if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st)) return 15;

  // a descriptor that was closed is refused
  if (close(fds[0]) != -1) return 16;
  puts("pipe: ok");
  return 0;
}
