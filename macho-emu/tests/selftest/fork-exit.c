// A forked guest process that exits without exec (Unicorn with a time limit: the child must not wait for the
// timer thread of the parent). Needs the Unicorn loader (no fork in --native).
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern pid_t test_fork(void) __asm__("_fork");
int main(void) {
  int st;
  pid_t pid = test_fork();
  if (pid == 0) _exit(5);
  if (pid < 0 || waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 5) return 1;
  puts("fork-exit: ok");
  return 0;
}
