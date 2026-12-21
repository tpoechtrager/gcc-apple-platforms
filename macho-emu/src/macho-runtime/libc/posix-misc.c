/* C library functions that Xcode's clang and libc++ import beyond the ones the Clang built by us needs:
   standard I/O on files, time conversion, math, UUID and address text conversion, and stubs of
   services that the emulator does not have. They fail the way a system without the feature does. The errno
   values are those of Darwin. */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>

size_t strnlen(const char*, size_t); /* not declared by the iOS 4.2 SDK */
#ifndef CLOCK_MONOTONIC /* the iOS 4.2 SDK has no clock_gettime; the C library has one */
#define CLOCK_MONOTONIC 6
extern int clock_gettime(int, struct timespec*);
#endif

extern int emu_dup2(int, int);

/* ---- standard I/O: unbuffered, so the file offset is the position of the stream ---- */

#define SEOF 0x20
#define SERR 0x40

/* Pushed back characters are kept in _ubuf of the FILE; _ur counts them. */
int ungetc(int c, FILE* fp) {
  if (c == EOF || fp->_ur >= (int)sizeof(fp->_ubuf))
    return EOF;
  fp->_ubuf[fp->_ur++] = (unsigned char)c;
  fp->_flags &= ~SEOF;
  return (unsigned char)c;
}

size_t fread(void* p, size_t size, size_t count, FILE* fp) {
  char* d = p;
  size_t want = size * count, got = 0;

  if (!size || !count)
    return 0;

  while (got < want && fp->_ur > 0)
    d[got++] = (char)fp->_ubuf[--fp->_ur];

  while (got < want) {
    ssize_t n = read(fp->_file, d + got, want - got);

    if (n <= 0) {
      fp->_flags |= n == 0 ? SEOF : SERR;
      break;
    }

    got += (size_t)n;
  }

  return got / size;
}

char* fgets(char* s, int n, FILE* fp) {
  int i = 0;

  if (n <= 0)
    return 0;

  while (i < n - 1) {
    int c = fgetc(fp);

    if (c == EOF)
      break;
    s[i++] = (char)c;

    if (c == '\n')
      break;
  }

  if (i == 0 && (fp->_flags & (SEOF | SERR)))
    return 0;
  s[i] = 0;
  return s;
}

int fileno(FILE* fp) {
  return fp->_file;
}

void clearerr(FILE* fp) {
  fp->_flags &= ~(SEOF | SERR);
}

int fseeko(FILE* fp, off_t off, int whence) {
  if (whence == SEEK_CUR)
    off -= fp->_ur;
  fp->_ur = 0;

  if (lseek(fp->_file, off, whence) < 0)
    return -1;
  fp->_flags &= ~SEOF;
  return 0;
}

int fseek(FILE* fp, long off, int whence) {
  return fseeko(fp, off, whence);
}

off_t ftello(FILE* fp) {
  off_t pos = lseek(fp->_file, 0, SEEK_CUR);
  return pos < 0 ? -1 : pos - fp->_ur;
}

long ftell(FILE* fp) {
  return (long)ftello(fp);
}

void rewind(FILE* fp) {
  fseeko(fp, 0, SEEK_SET);
  clearerr(fp);
}

int setvbuf(FILE* fp, char* buf, int mode, size_t size) {
  (void)fp;
  (void)buf;
  (void)mode;
  (void)size;
  return 0;
}

void setbuf(FILE* fp, char* buf) {
  (void)fp;
  (void)buf;
}

FILE* fopen_extsn(const char* path, const char* mode) __asm("_fopen$DARWIN_EXTSN");

FILE* fopen_extsn(const char* path, const char* mode) {
  return fopen(path, mode);
}

/* ---- copyfile: the data of a file, which is what libc++'s std::filesystem::copy_file asks for ---- */

struct copyfile_state {
  int unused;
};

void* copyfile_state_alloc(void) {
  return calloc(1, sizeof(struct copyfile_state));
}

int copyfile_state_free(void* state) {
  free(state);
  return 0;
}

int fcopyfile(int from, int to, void* state, unsigned flags) {
  char buf[8192];
  (void)state;

  if (!(flags & 8)) { /* COPYFILE_DATA: the only part that is copied */
    return 0;
  }

  for (;;) {
    ssize_t n = read(from, buf, sizeof buf), off = 0;

    if (n < 0)
      return -1;

    if (n == 0)
      return 0;

    while (off < n) {
      ssize_t w = write(to, buf + off, (size_t)(n - off));

      if (w <= 0)
        return -1;
      off += w;
    }
  }
}

/* ---- time ---- */

static long days_from_civil(long y, unsigned m, unsigned d) { /* m 1..12; days since 1970-01-01 */
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}

/* The local time zone is UTC, as for localtime. */
time_t mktime(struct tm* t) {
  long y = t->tm_year + 1900L, m = t->tm_mon;
  time_t secs;

  y += m / 12;
  m %= 12;

  if (m < 0) {
    m += 12;
    y--;
  }

  secs = (time_t)days_from_civil(y, (unsigned)m + 1, 1) * 86400 + (time_t)(t->tm_mday - 1) * 86400 +
         t->tm_hour * 3600L + t->tm_min * 60L + t->tm_sec;
  gmtime_r(&secs, t);
  t->tm_isdst = 0;
  return secs;
}

time_t timegm(struct tm* t) {
  return mktime(t);
}

static const char* const month_names[12] = {"January", "February", "March",     "April",   "May",      "June",
                                            "July",    "August",   "September", "October", "November", "December"};
static const char* const day_names[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

static int lower(int c) {
  return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* A name or its first three letters, in any case; returns the index or -1 and advances *s. */
static int match_name(const char** s, const char* const* names, int count) {
  for (int i = 0; i < count; i++) {
    const char* n = names[i];
    size_t k = 0;

    while (n[k] && lower((unsigned char)(*s)[k]) == lower((unsigned char)n[k]))
      k++;

    if (n[k] == 0) {
      *s += k;
      return i;
    }
  }

  for (int i = 0; i < count; i++) {
    const char* n = names[i];

    if (lower((unsigned char)(*s)[0]) == lower((unsigned char)n[0]) && lower((unsigned char)(*s)[1]) == lower((unsigned char)n[1]) &&
        lower((unsigned char)(*s)[2]) == lower((unsigned char)n[2])) {
      *s += 3;
      return i;
    }
  }

  return -1;
}

static int read_number(const char** s, int digits, int lo, int hi, int* out) {
  int v = 0, n = 0;

  while (n < digits && **s >= '0' && **s <= '9') {
    v = v * 10 + (**s - '0');
    (*s)++;
    n++;
  }

  if (!n || v < lo || v > hi)
    return 0;
  *out = v;
  return 1;
}

char* strptime(const char* s, const char* f, struct tm* t) {
  int v, pm = 0, hour12 = 0;

  while (*f) {
    if (*f == ' ' || *f == '\t' || *f == '\n') {
      while (*s == ' ' || *s == '\t' || *s == '\n')
        s++;
      f++;
      continue;
    }

    if (*f != '%') {
      if (*s++ != *f++)
        return 0;
      continue;
    }

    f++;

    if (*f == 'E' || *f == 'O')
      f++;

    switch (*f++) {
      case '%':
        if (*s++ != '%')
          return 0;
        break;
      case 'Y':
        if (!read_number(&s, 4, 0, 9999, &v))
          return 0;
        t->tm_year = v - 1900;
        break;
      case 'y':
        if (!read_number(&s, 2, 0, 99, &v))
          return 0;
        t->tm_year = v < 69 ? v + 100 : v;
        break;
      case 'm':
        if (!read_number(&s, 2, 1, 12, &v))
          return 0;
        t->tm_mon = v - 1;
        break;
      case 'd':
      case 'e':
        while (*s == ' ')
          s++;
        if (!read_number(&s, 2, 1, 31, &v))
          return 0;
        t->tm_mday = v;
        break;
      case 'H':
        if (!read_number(&s, 2, 0, 23, &t->tm_hour))
          return 0;
        break;
      case 'I':
        if (!read_number(&s, 2, 1, 12, &v))
          return 0;
        t->tm_hour = v % 12;
        hour12 = 1;
        break;
      case 'M':
        if (!read_number(&s, 2, 0, 59, &t->tm_min))
          return 0;
        break;
      case 'S':
        if (!read_number(&s, 2, 0, 61, &t->tm_sec))
          return 0;
        break;
      case 'j':
        if (!read_number(&s, 3, 1, 366, &v))
          return 0;
        t->tm_yday = v - 1;
        break;
      case 'b':
      case 'B':
      case 'h':
        if ((v = match_name(&s, month_names, 12)) < 0)
          return 0;
        t->tm_mon = v;
        break;
      case 'a':
      case 'A':
        if ((v = match_name(&s, day_names, 7)) < 0)
          return 0;
        t->tm_wday = v;
        break;
      case 'p':
        if (lower((unsigned char)s[0]) == 'p' && lower((unsigned char)s[1]) == 'm')
          pm = 1;
        else if (lower((unsigned char)s[0]) != 'a' || lower((unsigned char)s[1]) != 'm')
          return 0;
        s += 2;
        break;
      case 'n':
      case 't':
        while (*s == ' ' || *s == '\t' || *s == '\n')
          s++;
        break;
      case 'T': {
        char* e = strptime(s, "%H:%M:%S", t);

        if (!e)
          return 0;
        s = e;
        break;
      }
      case 'R': {
        char* e = strptime(s, "%H:%M", t);

        if (!e)
          return 0;
        s = e;
        break;
      }
      case 'D': {
        char* e = strptime(s, "%m/%d/%y", t);

        if (!e)
          return 0;
        s = e;
        break;
      }
      case 'F': {
        char* e = strptime(s, "%Y-%m-%d", t);

        if (!e)
          return 0;
        s = e;
        break;
      }
      case 'Z':
        while ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z'))
          s++;
        break;
      case 'z': {
        if (*s == 'Z') {
          s++;
          break;
        }

        if (*s != '+' && *s != '-')
          return 0;
        s++;
        if (!read_number(&s, 2, 0, 99, &v))
          return 0;
        if (*s == ':')
          s++;
        if (!read_number(&s, 2, 0, 59, &v))
          return 0;
        break;
      }
      default:
        return 0;
    }
  }

  if (hour12 && pm)
    t->tm_hour += 12;
  return (char*)s;
}

/* The tick of mach_absolute_time is a nanosecond. */
struct mach_timebase_info_data {
  uint32_t numer, denom;
};

uint64_t mach_absolute_time(void) {
  struct timespec ts;

  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* The clock does not stop while the host sleeps; neither does the monotonic clock of the emulator. */
uint64_t mach_continuous_time(void) {
  return mach_absolute_time();
}

uint64_t mach_approximate_time(void) {
  return mach_absolute_time();
}

uint64_t mach_continuous_approximate_time(void) {
  return mach_absolute_time();
}

int mach_timebase_info(struct mach_timebase_info_data* info) {
  info->numer = 1;
  info->denom = 1;
  return 0;
}

/* ---- math ---- */

extern double pow(double, double);

double exp2(double x) {
  return pow(2.0, x);
}

double ldexp(double x, int n) {
  /* x * 2^n in steps, so that neither the factor nor the intermediate result overflows or loses bits twice. */
  union {
    double d;
    uint64_t u;
  } f;

  if (x == 0 || x != x || x - x != 0)
    return x;

  while (n > 1023) {
    x *= 0x1p1023;
    n -= 1023;

    if (x - x != 0)
      return x;
  }

  while (n < -1022) {
    x *= 0x1p-1022 * 0x1p53;
    n += 1022 - 53;

    if (x == 0)
      return x;
  }

  f.u = (uint64_t)(0x3ff + n) << 52;
  return x * f.d;
}

intmax_t imaxabs(intmax_t j) {
  return j < 0 ? -j : j;
}

/* ---- UUID, random bytes, host identity ---- */

void uuid_unparse(const unsigned char uu[16], char out[37]) {
  static const char hex[] = "0123456789ABCDEF";
  int o = 0;

  for (int i = 0; i < 16; i++) {
    if (i == 4 || i == 6 || i == 8 || i == 10)
      out[o++] = '-';
    out[o++] = hex[uu[i] >> 4];
    out[o++] = hex[uu[i] & 15];
  }

  out[o] = 0;
}

int getentropy(void* buf, size_t len) {
  unsigned char* p = buf;

  if (len > 256) {
    errno = EIO;
    return -1;
  }

  while (len) {
    unsigned r = arc4random();

    for (int i = 0; i < 4 && len; i++, len--) {
      *p++ = (unsigned char)r;
      r >>= 8;
    }
  }

  return 0;
}

int gethostuuid(unsigned char uu[16], const struct timespec* wait) {
  (void)uu;
  (void)wait;
  errno = ENOTSUP;
  return -1;
}

/* ---- services that do not exist ---- */

int clonefile(const char* from, const char* to, unsigned flags) {
  (void)from;
  (void)to;
  (void)flags;
  errno = ENOTSUP; /* the caller copies the data */
  return -1;
}

int fsctl(const char* path, unsigned long request, void* data, unsigned options) {
  (void)path;
  (void)request;
  (void)data;
  (void)options;
  errno = ENOTSUP;
  return -1;
}

/* No other process shares a file with a guest process, so a lock is always granted. */
int flock(int fd, int op) {
  (void)fd;
  (void)op;
  return 0;
}

/* The checked variant of FD_SET: every descriptor is valid here. */
int __darwin_check_fd_set_overflow(int fd, const void* set, int unlimited) {
  (void)fd;
  (void)set;
  (void)unlimited;
  return 1;
}

int kdebug_trace(unsigned code, unsigned long a, unsigned long b, unsigned long c, unsigned long d) {
  (void)code;
  (void)a;
  (void)b;
  (void)c;
  (void)d;
  errno = ENOTSUP;
  return -1;
}

uint64_t kdebug_trace_string(unsigned debugid, uint64_t str_id, const char* str) {
  (void)debugid;
  (void)str_id;
  (void)str;
  return 0;
}

/* ---- threads ---- */

int pthread_condattr_init(void* attr) {
  memset(attr, 0, 16);
  return 0;
}

int pthread_condattr_destroy(void* attr) {
  (void)attr;
  return 0;
}

struct sched_param_ {
  int sched_priority;
};

int pthread_getschedparam(void* thread, int* policy, struct sched_param_* param) {
  (void)thread;
  *policy = 1; /* SCHED_OTHER */
  param->sched_priority = 31;
  return 0;
}

/* ---- address text ---- */

int inet_pton(int af, const char* src, void* dst) {
  unsigned char* d = dst;
  int i;

  if (af != AF_INET) {
    errno = EAFNOSUPPORT;
    return -1;
  }

  for (i = 0; i < 4; i++) {
    unsigned v = 0;
    int digits = 0;

    while (*src >= '0' && *src <= '9') {
      v = v * 10 + (unsigned)(*src++ - '0');

      if (++digits > 3 || v > 255)
        return 0;
    }

    if (!digits || (i < 3 && *src++ != '.'))
      return 0;
    d[i] = (unsigned char)v;
  }

  return *src ? 0 : 1;
}

const char* inet_ntop(int af, const void* src, char* dst, socklen_t size) {
  const unsigned char* s = src;
  char tmp[16];
  size_t n = 0;

  if (af != AF_INET) {
    errno = EAFNOSUPPORT;
    return 0;
  }

  for (int i = 0; i < 4; i++) {
    if (s[i] >= 100)
      tmp[n++] = (char)('0' + s[i] / 100);
    if (s[i] >= 10)
      tmp[n++] = (char)('0' + s[i] / 10 % 10);
    tmp[n++] = (char)('0' + s[i] % 10);
    if (i < 3)
      tmp[n++] = '.';
  }

  tmp[n] = 0;

  if (n + 1 > size) {
    errno = ENOSPC;
    return 0;
  }

  memcpy(dst, tmp, n + 1);
  return dst;
}

/* ---- strings, files and time stamps, as programs that Clang compiles (SQLite, for one) use them ---- */
#include <sys/stat.h>
#include <sys/time.h>

/* The SDK turns these into the checked variants below. */
#undef strlcpy
#undef strlcat

size_t strlcpy(char* dst, const char* src, size_t size) {
  size_t len = strlen(src);

  if (size) {
    size_t n = len < size - 1 ? len : size - 1;

    memcpy(dst, src, n);
    dst[n] = 0;
  }

  return len;
}

size_t strlcat(char* dst, const char* src, size_t size) {
  size_t dlen = strnlen(dst, size);

  if (dlen == size)
    return size + strlen(src);
  return dlen + strlcpy(dst + dlen, src, size - dlen);
}

/* The checked variants of the SDK headers: the object size is not checked (as for __strcpy_chk). */
size_t __strlcpy_chk(char* dst, const char* src, size_t size, size_t os) {
  (void)os;
  return strlcpy(dst, src, size);
}

size_t __strlcat_chk(char* dst, const char* src, size_t size, size_t os) {
  (void)os;
  return strlcat(dst, src, size);
}

/* Writes reach the host file at once, so there is nothing to flush. */
int fsync(int fd) {
  (void)fd;
  return 0;
}

static void to_timespec(const struct timeval* tv, struct timespec* ts) {
  ts[0].tv_sec = tv[0].tv_sec;
  ts[0].tv_nsec = tv[0].tv_usec * 1000L;
  ts[1].tv_sec = tv[1].tv_sec;
  ts[1].tv_nsec = tv[1].tv_usec * 1000L;
}

extern int futimens(int, const struct timespec[2]);
extern int utimensat(int, const char*, const struct timespec[2], int);

int futimes(int fd, const struct timeval tv[2]) {
  struct timespec ts[2];

  if (!tv)
    return futimens(fd, 0);
  to_timespec(tv, ts);
  return futimens(fd, ts);
}

int utimes(const char* path, const struct timeval tv[2]) {
  struct timespec ts[2];

  if (!tv)
    return utimensat(-2 /* AT_FDCWD */, path, 0, 0);
  to_timespec(tv, ts);
  return utimensat(-2, path, ts, 0);
}

void srandomdev(void) {
  srandom(arc4random());
}

/* ---- float variants of rounding: exact through double, as every float is a double ---- */
extern double ceil(double), floor(double), trunc(double), round(double), rint(double);

float ceilf(float x) {
  return (float)ceil(x);
}

float floorf(float x) {
  return (float)floor(x);
}

float truncf(float x) {
  return (float)trunc(x);
}

float roundf(float x) {
  return (float)round(x);
}

float rintf(float x) {
  return (float)rint(x);
}
