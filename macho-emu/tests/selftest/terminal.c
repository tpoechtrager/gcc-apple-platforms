/* isatty and TIOCGWINSZ; TIOCGETA, tcgetattr and tcsetattr fail with ENOTTY everywhere. "none": standard input, output and error are not terminals
   (and a file that the program opens is not one). "tty ROWS COLS": all three are a terminal of that size.
   Exit status 0, or the number of the failed check. */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

static int not_a_terminal(int fd) {
  struct winsize ws;
  struct termios t;

  errno = 0;
  if (isatty(fd) != 0 || errno != ENOTTY)
    return 1;
  errno = 0;
  if (ioctl(fd, TIOCGWINSZ, &ws) != -1 || errno != ENOTTY)
    return 1;
  errno = 0;
  if (ioctl(fd, TIOCGETA, &t) != -1 || errno != ENOTTY)
    return 1;
  errno = 0;
  if (tcgetattr(fd, &t) != -1 || errno != ENOTTY)
    return 1;
  return 0;
}

int main(int argc, char** argv) {
  struct winsize ws;
  struct termios t;
  int fd, i;

  if (argc < 2)
    return 100;

  fd = open("/dev/null", O_RDONLY);
  if (fd < 0 || not_a_terminal(fd))
    return 1;
  if (not_a_terminal(-1) || not_a_terminal(99))
    return 2;

  if (!strcmp(argv[1], "none")) {
    for (i = 0; i < 3; i++)
      if (not_a_terminal(i))
        return 3 + i;
    return 0;
  }

  if (strcmp(argv[1], "tty") || argc != 4)
    return 100;

  for (i = 0; i < 3; i++) {
    memset(&ws, 0xff, sizeof ws);
    if (isatty(i) != 1)
      return 10 + i;
    if (ioctl(i, TIOCGWINSZ, &ws) != 0 || ws.ws_row != atoi(argv[2]) || ws.ws_col != atoi(argv[3]))
      return 20 + i;
    errno = 0;
    if (tcgetattr(i, &t) != -1 || errno != ENOTTY)
      return 30 + i;
    errno = 0;
    if (ioctl(i, TIOCGETA, &t) != -1 || errno != ENOTTY)
      return 40 + i;
  }

  memset(&t, 0, sizeof t);
  errno = 0;
  if (tcsetattr(0, TCSANOW, &t) != -1 || errno != ENOTTY)
    return 50;
  return 0;
}
