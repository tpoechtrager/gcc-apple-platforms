// The functions that the C library has only as stubs: they fail the way a system without the feature does,
// with the errno values of Darwin (from the SDK headers). The numbers are checked here too.
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/xattr.h>
#include <termios.h>
#include <unistd.h>

#define FAILS(call, err) do { errno = 0; if ((call) != -1 || errno != (err)) { printf("stubs: %s: errno %d\n", #call, errno); return line; } } while (0)

int main(void) {
  char buf[16], name[16];
  int line = 1, optval = 0;
  socklen_t optlen = sizeof(optval);
  struct termios t;
  struct addrinfo *res = 0;
  if (EAFNOSUPPORT != 47 || ENOTSOCK != 38 || ENOTSUP != 45 || ENOTTY != 25 || EAI_FAIL != 4) return 100;
  FAILS(socket(AF_INET, SOCK_STREAM, 0), EAFNOSUPPORT);
  line++;
  FAILS(connect(3, 0, 0), ENOTSOCK);
  line++;
  FAILS(send(3, "x", 1, 0), ENOTSOCK);
  line++;
  FAILS(recv(3, buf, sizeof(buf), 0), ENOTSOCK);
  line++;
  FAILS(setsockopt(3, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)), ENOTSOCK);
  line++;
  FAILS(getsockopt(3, SOL_SOCKET, SO_REUSEADDR, &optval, &optlen), ENOTSOCK);
  line++;
  if (getaddrinfo("localhost", "80", 0, &res) != EAI_FAIL) return line;
  line++;
  freeaddrinfo(0);
  const char *msg = gai_strerror(EAI_FAIL);
  if (!msg || !*msg) return line;
  line++;
  FAILS(getxattr("/", "user.x", buf, sizeof(buf), 0, 0), ENOTSUP);
  line++;
  FAILS(setxattr("/", "user.x", "v", 1, 0, 0), ENOTSUP);
  line++;
  FAILS(removexattr("/", "user.x", 0), ENOTSUP);
  line++;
  FAILS(tcgetattr(0, &t), ENOTTY);
  line++;
  FAILS(tcsetattr(0, TCSANOW, &t), ENOTTY);
  (void)name;
  puts("stubs: ok");
  return 0;
}
