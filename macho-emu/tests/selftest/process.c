// Run with the emulator; child programs are Linux host executables.
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
extern pid_t test_fork(void) __asm__("_fork");
extern int test_execve(const char *, char *const [], char *const []) __asm__("_execve");
extern int posix_spawn(pid_t *, const char *, void *const *, void *const *, char *const [], char *const []);
extern int posix_spawnp(pid_t *, const char *, void *const *, void *const *, char *const [], char *const []);
extern int posix_spawn_file_actions_init(void **);
extern int posix_spawn_file_actions_addopen(void **, int, const char *, int, mode_t);
extern int posix_spawn_file_actions_adddup2(void **, int, int);
extern int posix_spawn_file_actions_addclose(void **, int);
extern int test_execv(const char *, char *const []) __asm__("_execv");
extern int posix_spawn_file_actions_destroy(void **);
#include <fcntl.h>
int main(void) {
  pid_t pid; int status, e;
  char *args[] = {"sh", "-c", "test \"$EMU_PROCESS_TEST\" = value && exit 37", 0};
  char *env[] = {"EMU_PROCESS_TEST=value", "PATH=/bin:/usr/bin", 0};
  e = posix_spawn(&pid, "/bin/sh", 0, 0, args, env);
  if (e || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 37) return 1;
  e = posix_spawnp(&pid, "sh", 0, 0, args, env);
  if (e || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 37) return 2;
  e = posix_spawn(&pid, "/no/such/program", 0, 0, args, env);
  if (e != ENOENT) return 3;
  pid = test_fork();
  if (pid == 0) { test_execve("/bin/sh", args, env); _exit(99); }
  if (pid < 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 37) return 4;
  void *actions;
  if (posix_spawn_file_actions_init(&actions) ||
      posix_spawn_file_actions_addopen(&actions, 8, "child.out", O_WRONLY|O_CREAT|O_TRUNC, 0600) ||
      posix_spawn_file_actions_adddup2(&actions, 8, 1) ||
      posix_spawn_file_actions_addclose(&actions, 8)) return 5;
  args[2] = "printf '%s' \"$INHERITED\"";
  e = posix_spawn(&pid, "/bin/sh", &actions, 0, args, environ);
  if (posix_spawn_file_actions_destroy(&actions) || e || wait(&status) != pid || status) return 6;
  char buf[16] = {0};
  int fd = open("child.out", O_RDONLY);
  if (fd < 0 || read(fd, buf, sizeof(buf)) != 5 || strcmp(buf, "guest")) return 7;
  close(fd);
  unlink("child.out");
  args[2] = "test \"$INHERITED\" = guest && exit 42";
  pid = test_fork();
  if (!pid) { test_execv("/bin/sh", args); _exit(99); }
  if (pid < 0 || wait4(pid, &status, 0, NULL) != pid || WEXITSTATUS(status) != 42) return 8;
  if (waitpid(pid, &status, 0) != -1 || errno != ECHILD) return 9;
  fd = open("/dev/null", O_WRONLY);
  if (fd < 0 || dup2(fd, 10) != 10 || write(10, "x", 1) != 1) return 10;
  close(10);
  close(fd);
  if (dup2(-1, 10) != -1 || errno != EBADF) return 11;
  puts("process: ok"); return 0;
}
