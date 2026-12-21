// Prints argv and two environment variables; the exit status is the first argument. Used by tests/binfmt-run.sh.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
  printf("argc=%d\n", argc);

  for (int i = 0; i < argc; i++) {
    printf("argv[%d]=%s\n", i, argv[i]);
  }

  printf("FOO=%s\n", getenv("FOO") ? getenv("FOO") : "(null)");
  return argc > 1 ? atoi(argv[1]) : 0;
}
