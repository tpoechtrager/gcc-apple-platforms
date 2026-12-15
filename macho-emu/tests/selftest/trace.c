/* A short Open, Write, Read, Unlink, Exit sequence for the check of --trace. argv[1] is the name of a scratch file. */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
  char buf[16];
  int fd;
  if (argc < 2) return 1;
  fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0600);
  if (fd < 0 || write(fd, "traced", 6) != 6) return 2;
  close(fd);
  fd = open(argv[1], O_RDONLY);
  if (fd < 0 || read(fd, buf, sizeof buf) != 6) return 3;
  close(fd);
  if (write(1, buf, 6) != 6) return 4;
  if (unlink(argv[1])) return 5;
  if (open("/no/such/trace-file", O_RDONLY) != -1) return 6;
  exit(7);
}
