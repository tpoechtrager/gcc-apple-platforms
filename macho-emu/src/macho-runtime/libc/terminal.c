/* Terminals: a descriptor is a terminal when the loader says that the host descriptor is one
   (src/loader/syscalls/terminal.cpp). The settings of a terminal can be neither read nor set. */
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

extern long emu_terminal_info(long fd); /* -1 or rows << 16 | columns */

int isatty(int fd) {
  if (emu_terminal_info(fd) >= 0)
    return 1;

  errno = ENOTTY;
  return 0;
}

static int get_winsize(int fd, struct winsize* ws) {
  long info = emu_terminal_info(fd);

  if (info < 0) {
    errno = ENOTTY;
    return -1;
  }

  memset(ws, 0, sizeof *ws);
  ws->ws_row = (unsigned short)(info >> 16);
  ws->ws_col = (unsigned short)(info & 0xffff);
  return 0;
}

/* tcgetattr fails on a terminal too, since tcsetattr cannot change the host terminal: a program that switches
   off echo for a password checks tcgetattr, often not tcsetattr, and would show the password. */
int tcgetattr(int fd, struct termios* t) {
  (void)fd;
  (void)t;
  errno = ENOTTY;
  return -1;
}

int tcsetattr(int fd, int actions, const struct termios* t) {
  (void)fd;
  (void)actions;
  (void)t;
  errno = ENOTTY;
  return -1;
}

/* Only TIOCGWINSZ; TIOCGETA fails like tcgetattr. */
int ioctl(int fd, unsigned long req, ...) {
  va_list ap;
  void* arg;

  va_start(ap, req);
  arg = va_arg(ap, void*);
  va_end(ap);

  if (req == TIOCGWINSZ)
    return get_winsize(fd, (struct winsize*)arg);
  if (req == TIOCGETA)
    return tcgetattr(fd, (struct termios*)arg);

  errno = ENOTTY;
  return -1;
}
