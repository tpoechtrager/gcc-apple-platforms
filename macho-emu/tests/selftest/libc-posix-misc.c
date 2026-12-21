// The C library functions that Xcode's clang imports (libc/posix-misc.c): stdio on files, time conversion,
// math, UUID and address text. Exit code 0 when all checks pass, else the number of the first failed check.
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

extern void uuid_unparse(const unsigned char*, char*);
extern uint64_t mach_absolute_time(void);
struct tb {
  uint32_t numer, denom;
};
extern int mach_timebase_info(struct tb*);
extern int getentropy(void*, size_t);
extern int flock(int, int);

static int check_no;
#define CHECK(c)          \
  do {                    \
    check_no++;           \
    if (!(c))             \
      return check_no;    \
  } while (0)

int main(void) {
  char path[] = "/tmp/libc-posix-misc-XXXXXX";
  int fd = mkstemp(path);
  CHECK(fd >= 0);
  CHECK(write(fd, "one\ntwo\nthree", 13) == 13);
  close(fd);

  FILE* f = fopen(path, "r");
  CHECK(f);
  char line[16];
  CHECK(fgets(line, sizeof line, f) && !strcmp(line, "one\n"));
  CHECK(ftell(f) == 4);
  CHECK(fseek(f, 8, SEEK_SET) == 0);
  CHECK(fread(line, 1, 3, f) == 3 && !memcmp(line, "thr", 3));
  CHECK(ungetc('X', f) == 'X' && fgetc(f) == 'X' && ftello(f) == 11);
  CHECK(fread(line, 1, 10, f) == 2 && feof(f) && !ferror(f));
  clearerr(f);
  CHECK(!feof(f));
  CHECK(fgets(line, sizeof line, f) == 0 && feof(f));
  rewind(f);
  CHECK(fgetc(f) == 'o' && fileno(f) == fileno(f) && fileno(f) > 2);
  fclose(f);
  unlink(path);

  struct tm t;
  memset(&t, 0, sizeof t);
  t.tm_year = 124; // 2024-02-30 12:00:00 normalizes to 2024-03-01
  t.tm_mon = 1;
  t.tm_mday = 30;
  t.tm_hour = 12;
  CHECK(mktime(&t) == 1709294400 && t.tm_mon == 2 && t.tm_mday == 1);
  struct tm at = {.tm_sec = 5, .tm_min = 4, .tm_hour = 3, .tm_mday = 1, .tm_mon = 2, .tm_year = 124, .tm_wday = 5};
  char astr[32];
  CHECK(!strcmp(asctime(&at), "Fri Mar  1 03:04:05 2024\n") && !strcmp(asctime_r(&at, astr), "Fri Mar  1 03:04:05 2024\n"));
  at.tm_mon = 12;
  CHECK(asctime_r(&at, astr) == 0 && errno == EOVERFLOW);
  memset(&t, 0, sizeof t);
  char* end = strptime("2023-11-05 07:08:09 tail", "%Y-%m-%d %H:%M:%S", &t);
  CHECK(end && !strcmp(end, " tail") && t.tm_year == 123 && t.tm_mon == 10 && t.tm_mday == 5 && t.tm_hour == 7 &&
        t.tm_min == 8 && t.tm_sec == 9);
  memset(&t, 0, sizeof t);
  CHECK(strptime("Mar 7 2021 11:30 PM", "%b %d %Y %I:%M %p", &t) && t.tm_mon == 2 && t.tm_mday == 7 && t.tm_hour == 23);
  CHECK(!strptime("x", "%Y", &t));

  CHECK(ldexp(1.5, 4) == 24.0 && ldexp(1.0, -1074) > 0 && ldexp(1.0, 1024) == INFINITY && ldexp(3.0, 0) == 3.0);
  CHECK(exp2(10.0) == 1024.0 && imaxabs(-5) == 5);

  volatile unsigned __int128 big = ((unsigned __int128)1 << 100) + 12345;
  volatile unsigned __int128 div = 1000;
  CHECK((uint64_t)(big / div) == (uint64_t)(((unsigned __int128)1 << 100) / 1000 + 12) );

  unsigned char uu[16] = {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0, 1, 2, 3, 4, 5, 6, 7, 8};
  char text[37];
  uuid_unparse(uu, text);
  CHECK(!strcmp(text, "12345678-9ABC-DEF0-0102-030405060708"));

  unsigned char addr[4];
  CHECK(inet_pton(AF_INET, "192.168.7.12", addr) == 1 && addr[0] == 192 && addr[3] == 12);
  CHECK(inet_pton(AF_INET, "1.2.3", addr) == 0);
  char buf[16];
  CHECK(inet_pton(AF_INET, "192.168.7.12", addr) == 1);
  CHECK(inet_ntop(AF_INET, addr, buf, sizeof buf) && !strcmp(buf, "192.168.7.12"));

  struct tb tb;
  CHECK(mach_timebase_info(&tb) == 0 && tb.numer && tb.denom);
  uint64_t t0 = mach_absolute_time();
  CHECK(mach_absolute_time() >= t0);
  unsigned char rnd[32] = {0};
  CHECK(getentropy(rnd, sizeof rnd) == 0);
  CHECK(getppid() > 0 || getppid() == 0);
  CHECK(flock(1, 2) == 0);
  return 0;
}
