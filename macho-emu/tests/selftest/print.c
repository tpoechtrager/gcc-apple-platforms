#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
static void bye(void) { puts("atexit"); }
int main(int argc, char **argv, char **envp)
{
  char b[80];
  long long ll = -1234567890123LL;
  unsigned long long ull = 18446744073709551615ULL;
  void *m;
  atexit(bye);
  printf("argc=%d argv1=%s env=%s\n", argc, argc > 1 ? argv[1] : "-", envp[0] ? envp[0] : "-");
  printf("[%d][%5d][%-5d][%05d][%+d][%u][%x][%X][%#x][%o]\n", -42, 42, 42, 42, 42, 4000000000u, 255, 255, 255, 8);
  printf("[%ld][%lld][%llu][%c][%s][%.3s][%10s][%-6s]\n", -5L, ll, ull, 'z', "str", "abcdef", "right", "left");
  printf("[%f][%.2f][%8.3f][%e][%g][%g][%g]\n", 3.14159265, 2.5, -1.0625, 12345.678, 0.0001, 1e20, 100.0);
  printf("[%p][%%][%hhd][%hd]\n", (void *) 0x1234, 300, 70000);
  snprintf(b, 8, "%s", "truncated string");
  printf("[%s][%d]\n", b, snprintf(0, 0, "%d", 12345));
  m = malloc(1000);
  memset(m, 'x', 999);
  ((char *) m)[999] = 0;
  printf("%d %d %d\n", (int) strlen(m), !!isalpha('q'), !!isdigit('q'));
  m = realloc(m, 5000);
  printf("%d\n", (int) strlen(m));
  free(m);
  printf("%d\n", (int) (((unsigned) argv) % 4));
  return 0;
}
