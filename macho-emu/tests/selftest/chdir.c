// chdir: relative paths follow it, getcwd reports it, errors are those of the host in Darwin numbers.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void) {
  char old[256], now[256], dir[64];
  struct stat st;
  if (!getcwd(old, sizeof(old))) return 1;
  snprintf(dir, sizeof(dir), "/tmp/macho-emu-chdir-%d", (int)getpid());
  rmdir(dir);
  if (mkdir(dir, 0700) || chdir(dir)) return 2;
  if (!getcwd(now, sizeof(now)) || strcmp(now, dir)) return 3;
  int fd = open("relative.txt", O_WRONLY | O_CREAT, 0600);   // lands in dir
  if (fd < 0) return 4;
  close(fd);
  if (chdir("/tmp/macho-emu-no-such-dir") != -1 || errno != ENOENT) return 5;
  if (chdir("relative.txt") != -1 || errno != ENOTDIR) return 6;
  if (!getcwd(now, sizeof(now)) || strcmp(now, dir)) return 7;   // a failed chdir keeps the directory
  if (stat("relative.txt", &st)) return 8;
  if (unlink("relative.txt") || chdir(old) || rmdir(dir)) return 9;
  if (!getcwd(now, sizeof(now)) || strcmp(now, old)) return 10;
  puts("chdir: ok");
  return 0;
}
