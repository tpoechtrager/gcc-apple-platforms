/* File information and error numbers through the loader: fstat, stat, lstat, access, fcntl(F_GETPATH), realpath,
   getcwd and the Darwin errno values of the host system calls. Exit status 0, or the number of the failed check. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
  struct stat st, ls;
  char buf[PATH_MAX], cwd[PATH_MAX], real[PATH_MAX], name[400];
  const char *file = "hostio.tmp";
  int fd = open(file, O_RDWR | O_CREAT | O_TRUNC, 0600);
  if (fd < 0) return 1;
  if (write(fd, "hello", 5) != 5) return 2;
  if (fstat(fd, &st) || st.st_size != 5 || !S_ISREG(st.st_mode) || st.st_nlink != 1 || st.st_mtime < 1000000000) return 3;
  if (stat(file, &ls) || ls.st_ino != st.st_ino || ls.st_mtime != st.st_mtime) return 4;
  if (lstat(file, &ls) || ls.st_size != 5) return 5;
  if (access(file, F_OK) || access(file, R_OK | W_OK)) return 6;
  if (!getcwd(cwd, sizeof cwd) || !realpath(".", real) || strcmp(cwd, real)) return 7;
  if (fcntl(fd, F_GETPATH, buf) || strcmp(buf, strcat(strcat(strcpy(name, real), "/"), file))) return 8;
  close(fd);
  if (stat("/no/such/file", &st) != -1 || errno != ENOENT) return 9;
  if (stat("hostio.tmp/x", &st) != -1 || errno != ENOTDIR) return 10;
  memset(name, 'a', sizeof name - 1);
  name[sizeof name - 1] = 0;
  if (stat(name, &st) != -1 || errno != ENAMETOOLONG || errno != 63) return 11;
  if (access("/no/such/file", F_OK) != -1 || errno != ENOENT) return 12;
  if (unlink(file)) return 13;
  if (stat(file, &st) != -1 || errno != ENOENT) return 14;
  return 0;
}
