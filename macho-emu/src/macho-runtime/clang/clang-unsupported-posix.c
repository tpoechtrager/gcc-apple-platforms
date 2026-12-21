/* Sockets, extended attributes and terminal attributes: the emulator has none of them. The functions fail
   the way a system without the feature does, so that a program that tests for the feature takes its other
   path (no abort). The errno values are those of Darwin, from the SDK headers. */
#include <errno.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/xattr.h>
#include <termios.h>

int socket(int domain, int type, int protocol) {
  (void)domain;
  (void)type;
  (void)protocol;
  errno = EAFNOSUPPORT;
  return -1;
}

/* No descriptor is a socket. */
int connect(int fd, const struct sockaddr* addr, socklen_t len) {
  (void)fd;
  (void)addr;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

ssize_t send(int fd, const void* buf, size_t len, int flags) {
  (void)fd;
  (void)buf;
  (void)len;
  (void)flags;
  errno = ENOTSOCK;
  return -1;
}

ssize_t recv(int fd, void* buf, size_t len, int flags) {
  (void)fd;
  (void)buf;
  (void)len;
  (void)flags;
  errno = ENOTSOCK;
  return -1;
}

int setsockopt(int fd, int level, int name, const void* value, socklen_t len) {
  (void)fd;
  (void)level;
  (void)name;
  (void)value;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int getsockopt(int fd, int level, int name, void* value, socklen_t* len) {
  (void)fd;
  (void)level;
  (void)name;
  (void)value;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int getaddrinfo(const char* host, const char* service, const struct addrinfo* hints,
                struct addrinfo** res) {
  (void)host;
  (void)service;
  (void)hints;
  *res = 0;
  return EAI_FAIL;
}

void freeaddrinfo(struct addrinfo* ai) {
  (void)ai;
}

const char* gai_strerror(int code) {
  (void)code;
  return "Non-recoverable failure in name resolution";
}

ssize_t getxattr(const char* path, const char* name, void* value, size_t size, u_int32_t position,
                 int options) {
  (void)path;
  (void)name;
  (void)value;
  (void)size;
  (void)position;
  (void)options;
  errno = ENOTSUP;
  return -1;
}

int setxattr(const char* path, const char* name, const void* value, size_t size,
             u_int32_t position, int options) {
  (void)path;
  (void)name;
  (void)value;
  (void)size;
  (void)position;
  (void)options;
  errno = ENOTSUP;
  return -1;
}

int removexattr(const char* path, const char* name, int options) {
  (void)path;
  (void)name;
  (void)options;
  errno = ENOTSUP;
  return -1;
}

/* Every descriptor is not a terminal. */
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

/* More socket calls, as Xcode's clang imports them (the connection to a remote cache or a build service). */
#include <net/if.h>
#include <sys/uio.h>

int accept(int fd, struct sockaddr* addr, socklen_t* len) {
  (void)fd;
  (void)addr;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int bind(int fd, const struct sockaddr* addr, socklen_t len) {
  (void)fd;
  (void)addr;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int listen(int fd, int backlog) {
  (void)fd;
  (void)backlog;
  errno = ENOTSOCK;
  return -1;
}

int getpeername(int fd, struct sockaddr* addr, socklen_t* len) {
  (void)fd;
  (void)addr;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int getsockname(int fd, struct sockaddr* addr, socklen_t* len) {
  (void)fd;
  (void)addr;
  (void)len;
  errno = ENOTSOCK;
  return -1;
}

int shutdown(int fd, int how) {
  (void)fd;
  (void)how;
  errno = ENOTSOCK;
  return -1;
}

ssize_t recvfrom(int fd, void* buf, size_t len, int flags, struct sockaddr* addr, socklen_t* alen) {
  (void)fd;
  (void)buf;
  (void)len;
  (void)flags;
  (void)addr;
  (void)alen;
  errno = ENOTSOCK;
  return -1;
}

ssize_t recvmsg(int fd, struct msghdr* msg, int flags) {
  (void)fd;
  (void)msg;
  (void)flags;
  errno = ENOTSOCK;
  return -1;
}

ssize_t sendmsg(int fd, const struct msghdr* msg, int flags) {
  (void)fd;
  (void)msg;
  (void)flags;
  errno = ENOTSOCK;
  return -1;
}

/* There are no network interfaces. */
int getifaddrs(void** list) {
  (void)list;
  errno = ENOTSUP;
  return -1;
}

void freeifaddrs(void* list) {
  (void)list;
}

unsigned if_nametoindex(const char* name) {
  (void)name;
  errno = ENXIO;
  return 0;
}
