// rmdir, mkstemp and atof. The test makes a directory in /tmp.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void) {
  char a[96], b[96], bad[96], dir[64], prefix[96];
  struct stat st;
  snprintf(dir, sizeof(dir), "/tmp/macho-emu-mkstemp-%d", (int)getpid());
  rmdir(dir);   // from an earlier run
  if (mkdir(dir, 0700)) return 1;
  snprintf(a, sizeof(a), "%s/fileXXXXXX", dir);
  snprintf(b, sizeof(b), "%s/fileXXXXXX", dir);
  snprintf(prefix, sizeof(prefix), "%s/file", dir);
  int fa = mkstemp(a), fb = mkstemp(b);
  if (fa < 0 || fb < 0 || fa == fb) return 2;
  if (!strcmp(a, b) || strncmp(a, prefix, strlen(prefix)) || strlen(a) != strlen(prefix) + 6 || !strcmp(a + strlen(prefix), "XXXXXX")) return 3;
  if (stat(a, &st) || (st.st_mode & 0777) != 0600 || !S_ISREG(st.st_mode)) return 4;
  if (write(fa, "x", 1) != 1) return 5;   // opened for writing
  close(fa);
  close(fb);
  // a template without the six X, or too short
  snprintf(bad, sizeof(bad), "%s/fileXXXXX", dir);
  if (mkstemp(bad) != -1 || errno != EINVAL) return 6;
  strcpy(bad, "XXX");
  if (mkstemp(bad) != -1 || errno != EINVAL) return 7;
  // a directory that does not exist gives the error of open
  strcpy(bad, "/tmp/macho-emu-no-such-dir/fileXXXXXX");
  if (mkstemp(bad) != -1 || errno != ENOENT) return 8;
  // rmdir of a directory that is not empty, then empty
  if (rmdir(dir) != -1 || errno != ENOTEMPTY) return 9;
  if (unlink(a) || unlink(b)) return 10;
  if (rmdir(dir)) return 11;
  if (stat(dir, &st) != -1) return 12;
  if (rmdir(dir) != -1 || errno != ENOENT) return 13;
  if (atof("2.5") != 2.5 || atof("-1e2xyz") != -100.0 || atof("junk") != 0.0 || atof("  .25") != 0.25) return 14;
  puts("mkstemp: ok");
  return 0;
}
