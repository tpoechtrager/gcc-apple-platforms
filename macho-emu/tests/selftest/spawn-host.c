// posix_spawn and posix_spawnp of programs of the host (ELF or scripts, not Mach-O files): the exit status through
// waitpid, the guest's environment, file actions that put the output on a pipe, the working directory and the errors.
// The exit code is the number of the first failed check.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
// Declared here: the iOS 4.2 SDK has no spawn.h, and the watchOS SDKs mark the functions unavailable.
typedef void* posix_spawn_file_actions_t;
int posix_spawn(int*, const char*, const posix_spawn_file_actions_t*, const void*, char* const[], char* const[]);
int posix_spawnp(int*, const char*, const posix_spawn_file_actions_t*, const void*, char* const[], char* const[]);
int posix_spawn_file_actions_init(posix_spawn_file_actions_t*);
int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t*);
int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t*, int, int);
int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t*, int);
int posix_spawnattr_init(void**);
int posix_spawnattr_destroy(void**);
int posix_spawnattr_setflags(void**, short);
int posix_spawnattr_getflags(void* const*, short*);

static int n;
#define CHECK(c)    \
  do {              \
    n++;            \
    if (!(c))       \
      return n;     \
  } while (0)

// Runs the program with its output on a pipe. Returns the exit status, or -1; the output is in OUT.
static int run(int search, const char* prog, char* const argv[], char* const envp[], char* out, size_t size) {
  int fds[2], pid, status;
  posix_spawn_file_actions_t fa;
  size_t got = 0;
  ssize_t r;

  if (pipe(fds))
    return -1;
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_adddup2(&fa, fds[1], 1);
  posix_spawn_file_actions_addclose(&fa, fds[0]);
  posix_spawn_file_actions_addclose(&fa, fds[1]);
  int e = search ? posix_spawnp(&pid, prog, &fa, 0, argv, envp) : posix_spawn(&pid, prog, &fa, 0, argv, envp);
  posix_spawn_file_actions_destroy(&fa);
  close(fds[1]);

  if (e) {
    close(fds[0]);
    errno = e;
    return -1;
  }

  while (got + 1 < size && (r = read(fds[0], out + got, size - 1 - got)) > 0)
    got += (size_t)r;
  out[got] = 0;
  close(fds[0]);

  if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
    return -1;
  return WEXITSTATUS(status);
}

int main(void) {
  char out[512];
  char* const envp[] = {"SPAWN_TEST=guest value", "PATH=/usr/bin:/bin", 0};

  // The exit status of a shell.
  char* sh7[] = {"sh", "-c", "exit 7", 0};
  CHECK(run(0, "/bin/sh", sh7, envp, out, sizeof out) == 7);

  // The attributes: POSIX_SPAWN_CLOEXEC_DEFAULT (0x4000, set by the clang of the Command Line Tools) is accepted,
  // another flag is refused (ENOTSUP).
  void* attr;
  short flags = 0;
  int pid, status;
  CHECK(posix_spawnattr_init(&attr) == 0 && posix_spawnattr_getflags(&attr, &flags) == 0 && flags == 0);
  CHECK(posix_spawnattr_setflags(&attr, 0x4000) == 0 && posix_spawnattr_getflags(&attr, &flags) == 0 && flags == 0x4000);
  CHECK(posix_spawn(&pid, "/bin/sh", 0, &attr, sh7, envp) == 0 && waitpid(pid, &status, 0) == pid);
  CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 7);
  CHECK(posix_spawnattr_setflags(&attr, 0x1) == 0 && posix_spawn(&pid, "/bin/sh", 0, &attr, sh7, envp) == ENOTSUP);
  CHECK(posix_spawnattr_destroy(&attr) == 0 && attr == 0);

  // The guest environment, found through PATH of the guest (env prints what it was given).
  char* envv[] = {"env", 0};
  CHECK(run(1, "env", envv, envp, out, sizeof out) == 0);
  CHECK(strstr(out, "SPAWN_TEST=guest value\n") && strstr(out, "PATH=/usr/bin:/bin\n"));
  CHECK(!strstr(out, "HOME="));

  // Arguments reach the program unchanged, with spaces and quotes.
  char* sh_args[] = {"sh", "-c", "printf '[%s][%s]' \"$1\" \"$2\"", "sh", "a b", "c'd", 0};
  CHECK(run(0, "/bin/sh", sh_args, envp, out, sizeof out) == 0 && !strcmp(out, "[a b][c'd]"));

  // A script with a #! line.
  char script[64];
  snprintf(script, sizeof script, "/tmp/emu-spawn-%d.sh", (int)getpid());
  int fd = open(script, O_WRONLY | O_CREAT | O_TRUNC, 0755);
  CHECK(fd >= 0);
  const char* body = "#!/bin/sh\necho script $1\nexit 9\n";
  CHECK(write(fd, body, strlen(body)) == (ssize_t)strlen(body));
  close(fd);
  chmod(script, 0755);
  char* sc[] = {script, "arg", 0};
  CHECK(run(0, script, sc, envp, out, sizeof out) == 9 && !strcmp(out, "script arg\n"));
  unlink(script);

  // The working directory of the guest.
  CHECK(chdir("/usr") == 0);
  char* pwd[] = {"sh", "-c", "pwd", 0};
  CHECK(run(0, "/bin/sh", pwd, envp, out, sizeof out) == 0 && !strcmp(out, "/usr\n"));

  // A program that does not exist, and one that is not allowed to run.
  CHECK(run(0, "/no/such/program", sh7, envp, out, sizeof out) == -1 && errno == ENOENT);
  char* nope[] = {"nope-program-xyz", 0};
  CHECK(run(1, "nope-program-xyz", nope, envp, out, sizeof out) == -1 && errno == ENOENT);
  CHECK(run(0, "/etc/passwd", nope, envp, out, sizeof out) == -1 && errno == EACCES);

  // A signal ends the child: the status reports it.
  char* kill9[] = {"sh", "-c", "kill -9 $$", 0};
  CHECK(posix_spawn(&pid, "/bin/sh", 0, 0, kill9, envp) == 0);
  CHECK(waitpid(pid, &status, 0) == pid && WIFSIGNALED(status) && WTERMSIG(status) == 9);
  return 0;
}
