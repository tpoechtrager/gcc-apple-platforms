// setenv, unsetenv and execvp (PATH search with the current environment). Needs the Unicorn loader and host sh.
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern pid_t test_fork(void) __asm__("_fork");
extern int test_execvp(const char *, char *const []) __asm__("_execvp");

// Runs execvp in a child and returns what it printed (or the exec errno as text).
static int run(char *const argv[], char *out, int size, int *status) {
  int o[2];
  if (pipe(o)) return 1;
  pid_t pid = test_fork();
  if (pid < 0) return 2;
  if (pid == 0) {
    dup2(o[1], 1);
    close(o[0]);
    close(o[1]);
    test_execvp(argv[0], argv);
    _exit(errno + 100);
  }
  close(o[1]);
  int n = 0, r;
  while ((r = read(o[0], out + n, size - 1 - n)) > 0) n += r;
  out[n] = 0;
  close(o[0]);
  return waitpid(pid, status, 0) == pid ? 0 : 3;
}

int main(void) {
  char buf[64];
  int st, i;
  char name[16];
  if (getenv("EXEC_ENV_X")) return 1;
  if (setenv("EXEC_ENV_X", "one", 0) || strcmp(getenv("EXEC_ENV_X"), "one")) return 2;
  if (setenv("EXEC_ENV_X", "two", 0) || strcmp(getenv("EXEC_ENV_X"), "one")) return 3;   // no overwrite
  if (setenv("EXEC_ENV_X", "three", 1) || strcmp(getenv("EXEC_ENV_X"), "three")) return 4;
  if (setenv("", "x", 1) != -1 || errno != EINVAL) return 5;
  if (setenv("A=B", "x", 1) != -1 || errno != EINVAL) return 6;
  if (unsetenv("A=B") != -1 || errno != EINVAL) return 7;
  for (i = 0; i < 100; i++) {   // the array grows
    snprintf(name, sizeof(name), "EXEC_ENV_%d", i);
    if (setenv(name, name, 1)) return 8;
  }
  for (i = 0; i < 100; i++) {
    snprintf(name, sizeof(name), "EXEC_ENV_%d", i);
    if (strcmp(getenv(name), name)) return 9;
  }
  if (unsetenv("EXEC_ENV_50") || getenv("EXEC_ENV_50") || !getenv("EXEC_ENV_49") || !getenv("EXEC_ENV_51")) return 10;
  if (unsetenv("EXEC_ENV_NOT_SET")) return 11;
  if (!getenv("INHERITED") || strcmp(getenv("INHERITED"), "guest")) return 12;   // the original variables stay

  // execvp finds sh through PATH and passes the current environment
  char *sh[] = {"sh", "-c", "echo $EXEC_ENV_X $EXEC_ENV_7 $INHERITED", 0};
  if (run(sh, buf, sizeof(buf), &st)) return 13;
  if (strcmp(buf, "three EXEC_ENV_7 guest\n") || !WIFEXITED(st) || WEXITSTATUS(st)) return 14;
  // a name that does not exist in PATH: ENOENT (+100 from the child)
  char *none[] = {"no-such-program-in-path", 0};
  if (run(none, buf, sizeof(buf), &st)) return 15;
  if (!WIFEXITED(st) || WEXITSTATUS(st) != 100 + ENOENT) return 16;
  // PATH is read from the current environment
  if (setenv("PATH", "/nonexistent:/bin", 1)) return 17;
  if (run(sh, buf, sizeof(buf), &st) || strcmp(buf, "three EXEC_ENV_7 guest\n")) return 18;
  if (setenv("PATH", "/nonexistent", 1)) return 19;
  if (run(sh, buf, sizeof(buf), &st) || !WIFEXITED(st) || WEXITSTATUS(st) != 100 + ENOENT) return 20;
  // a name with a slash is used as it is
  char *abs[] = {"/bin/sh", "-c", "echo abs", 0};
  if (run(abs, buf, sizeof(buf), &st) || strcmp(buf, "abs\n")) return 21;
  puts("exec-env: ok");
  return 0;
}
