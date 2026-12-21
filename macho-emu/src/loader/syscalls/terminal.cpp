// Call::TerminalInfo: whether a guest descriptor is a terminal of the host.
#include "core/machine.h"
#include "host.h"
#include <sys/ioctl.h>
#include <unistd.h>

// Call::TerminalInfo(fd): -1 when FD is not a host descriptor of the guest (standard input, output, error or
// a file that the program opened) or not a terminal. Else the window size of the host terminal, rows in the
// high 16 bits and columns in the low 16 bits. A terminal that does not report a size gets 24 rows and 80
// columns.
void Syscalls::sysTerminalInfo(uint64_t fd) {
  if (fd > 2 && !files.count((int)fd)) {
    machine.setRet(-1);
    return;
  }

  if (!isatty((int)fd)) {
    machine.setRet(-1);
    return;
  }

  winsize ws;
  unsigned rows = 24, cols = 80;

  if (ioctl((int)fd, TIOCGWINSZ, &ws) == 0 && ws.ws_row && ws.ws_col) {
    rows = ws.ws_row;
    cols = ws.ws_col;
  }

  machine.setRet((int64_t)(rows << 16 | cols));
}
