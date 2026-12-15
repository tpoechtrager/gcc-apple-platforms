// The harness passes one argument. The child gets only argv[0].
#include <spawn.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
  if (argc == 1) {
    // A bad write reports SIGSEGV (112) natively and a write fault (113) in Unicorn.
    *(volatile int *)0 = 1;
    return 1;
  }

  char *args[] = {argv[0], 0};
  char *env[] = {0};
  pid_t pid;
  int status;

  if (posix_spawn(&pid, argv[0], 0, 0, args, env))
    return 2;

  if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
    return 3;

  return WEXITSTATUS(status);
}
