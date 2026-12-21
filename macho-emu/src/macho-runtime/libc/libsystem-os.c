/* What Xcode's ld, libcodedirectory, libLTO and libswiftDemangle import from libSystem beyond what the C library of
   the emulator had: string and path functions, mkdtemp and mkpath_np, the page size variables, the os_unfair_lock
   family, the _simple_ string buffers of libsystem_platform (ld of the Command Line Tools), and stubs for logging,
   signposts and XPC (they do nothing). */
#include <errno.h>
#include <mach/mach_types.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef CLOCK_MONOTONIC /* the iOS 4.2 SDK has no clock_gettime and clockid_t; the C library has one */
typedef int clockid_t;
extern int clock_gettime(clockid_t, struct timespec*);
#endif

extern void emu_lock(volatile int* lock);
extern void emu_unlock(volatile int* lock);
extern void uuid_unparse(const unsigned char uu[16], char out[37]);

/* ---- strings ---- */
char* strtok_r(char* s, const char* delim, char** save) {
  if (!s)
    s = *save;
  s += strspn(s, delim);

  if (!*s) {
    *save = s;
    return 0;
  }

  char* end = s + strcspn(s, delim);

  if (*end)
    *end++ = 0;
  *save = end;
  return s;
}

char* strtok(char* s, const char* delim) {
  static char* save;

  return strtok_r(s, delim, &save);
}

int vasprintf(char** out, const char* fmt, va_list ap) {
  va_list copy;

  va_copy(copy, ap);
  int n = vsnprintf(0, 0, fmt, copy);
  va_end(copy);

  if (n < 0 || !(*out = malloc((size_t)n + 1))) {
    *out = 0;
    return -1;
  }

  vsnprintf(*out, (size_t)n + 1, fmt, ap);
  return n;
}

int asprintf(char** out, const char* fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  int n = vasprintf(out, fmt, ap);
  va_end(ap);
  return n;
}

/* ---- path names ---- */
/* The part after the last slash. Trailing slashes are cut off in the string itself, as POSIX allows. */
char* basename(char* path) {
  if (!path || !*path)
    return ".";

  size_t n = strlen(path);

  while (n > 1 && path[n - 1] == '/')
    path[--n] = 0;

  if (n == 1 && path[0] == '/')
    return path;

  char* slash = strrchr(path, '/');

  return slash ? slash + 1 : path;
}

/* The part before the last component, in the buffer (PATH_MAX bytes); 0 and ENAMETOOLONG when it does not fit. */
char* dirname_r(const char* path, char* dname) {
  size_t n = path ? strlen(path) : 0, end;

  if (n >= 1024) {
    errno = ENAMETOOLONG;
    return 0;
  }

  while (n > 1 && path[n - 1] == '/')
    n--;
  end = n;

  while (end > 0 && path[end - 1] != '/')
    end--;

  if (end == 0) {
    strcpy(dname, ".");
    return dname;
  }

  while (end > 1 && path[end - 1] == '/')
    end--;
  memcpy(dname, path, end);
  dname[end] = 0;
  return dname;
}

/* ---- files ---- */
char* mkdtemp(char* tmpl) {
  static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  size_t len = strlen(tmpl);
  char* x = tmpl + len - 6;

  if (len < 6 || strcmp(x, "XXXXXX")) {
    errno = EINVAL;
    return 0;
  }

  for (int i = 0; i < 100; i++) {
    for (int k = 0; k < 6; k++)
      x[k] = chars[arc4random() % 62];

    if (mkdir(tmpl, 0700) == 0)
      return tmpl;

    if (errno != EEXIST)
      return 0;
  }

  return 0;
}

/* mkdir -p: 0 or the errno value (not -1). */
int mkpath_np(const char* path, mode_t mode) {
  char* copy = malloc(strlen(path) + 1);
  int err = 0;

  if (!copy)
    return ENOMEM;
  strcpy(copy, path);

  for (char* p = copy + (copy[0] == '/'); ; p++) {
    if (*p == '/' || !*p) {
      char c = *p;

      *p = 0;

      if (copy[0] && mkdir(copy, mode) < 0 && errno != EEXIST) {
        err = errno;
        break;
      }

      *p = c;

      if (!c)
        break;
    }
  }

  free(copy);
  return err;
}

ssize_t fgetxattr(int fd, const char* name, void* value, size_t size, uint32_t position, int options) {
  (void)fd;
  (void)name;
  (void)value;
  (void)size;
  (void)position;
  (void)options;
  errno = ENOTSUP;
  return -1;
}

/* ---- random numbers, time, the page size ---- */
void arc4random_buf(void* buf, size_t n) {
  unsigned char* p = buf;

  while (n) {
    unsigned r = arc4random();

    for (int i = 0; i < 4 && n; i++, n--) {
      *p++ = (unsigned char)r;
      r >>= 8;
    }
  }
}

void uuid_clear(unsigned char uu[16]) {
  memset(uu, 0, 16);
}

int uuid_is_null(const unsigned char uu[16]) {
  for (int i = 0; i < 16; i++)
    if (uu[i])
      return 0;
  return 1;
}

/* A version 4 UUID (random, with the variant bits). */
void uuid_generate_random(unsigned char uu[16]) {
  arc4random_buf(uu, 16);
  uu[6] = (unsigned char)((uu[6] & 0x0f) | 0x40);
  uu[8] = (unsigned char)((uu[8] & 0x3f) | 0x80);
}

void uuid_unparse_upper(const unsigned char uu[16], char out[37]) {
  uuid_unparse(uu, out); /* uuid_unparse writes capitals */
}

uint64_t clock_gettime_nsec_np(clockid_t clock) {
  struct timespec ts;

  if (clock_gettime(clock, &ts) != 0)
    return 0;
  return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* The page size of the program's platform: 16 KiB on arm64 and arm64_32, 4 KiB on x86_64 (as getpagesize). */
#if defined(__aarch64__)
vm_size_t vm_page_size = 16384, vm_page_mask = 16383;
int vm_page_shift = 14;
#else
vm_size_t vm_page_size = 4096, vm_page_mask = 4095;
int vm_page_shift = 12;
#endif

/* ---- diagnostics ---- */
void abort_report_np(const char* fmt, ...) {
  char buf[512];
  va_list ap;

  va_start(ap, fmt);
  int n = vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);

  if (n > 0) {
    write(2, buf, (size_t)(n < (int)sizeof buf ? n : (int)sizeof buf - 1));
    write(2, "\n", 1);
  }

  abort();
}

/* ---- os_unfair_lock: a word that is 0 when unlocked (the lock of the C library) ---- */
void os_unfair_lock_lock(volatile int* lock) {
  emu_lock(lock);
}

void os_unfair_lock_lock_with_options(volatile int* lock, unsigned long options) {
  (void)options;
  emu_lock(lock);
}

_Bool os_unfair_lock_trylock(volatile int* lock) {
  int free = 0;

  return __atomic_compare_exchange_n(lock, &free, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
}

void os_unfair_lock_unlock(volatile int* lock) {
  emu_unlock(lock);
}

/* os_lock_t of <os/lock_private.h>: a pointer to the type of the lock, then the lock word. */
char os_lock_type_unfair[32] __asm__("__os_lock_type_unfair");

void os_lock_lock(void* lock) {
  emu_lock((volatile int*)((char*)lock + sizeof(void*)));
}

/* ---- _simple_*: the string buffers of libsystem_platform (the error messages of ld's mach_o::Error) ---- */
struct simple_string {
  char* buf;
  char* ptr; /* where the next text is appended */
  char* end; /* buf plus the size of the allocation */
};

static int simple_reserve(struct simple_string* b, size_t n) {
  size_t used = (size_t)(b->ptr - b->buf), size = (size_t)(b->end - b->buf);

  if (used + n < size)
    return 0;

  while (size <= used + n)
    size *= 2;

  char* buf = realloc(b->buf, size);

  if (!buf)
    return -1;
  b->buf = buf;
  b->ptr = buf + used;
  b->end = buf + size;
  return 0;
}

void* _simple_salloc(void) {
  struct simple_string* b = malloc(sizeof *b);

  if (!b)
    return 0;
  b->buf = malloc(128);

  if (!b->buf) {
    free(b);
    return 0;
  }

  b->buf[0] = 0;
  b->ptr = b->buf;
  b->end = b->buf + 128;
  return b;
}

void _simple_sfree(void* b) {
  if (b) {
    free(((struct simple_string*)b)->buf);
    free(b);
  }
}

char* _simple_string(void* b) {
  return ((struct simple_string*)b)->buf;
}

/* Appends go to the end of the text, which the caller may have changed through _simple_string. */
int _simple_sresize(void* b) {
  struct simple_string* s = b;

  s->ptr = s->buf + strlen(s->buf);
  return 0;
}

/* 0 on success, -1 when the memory is missing. */
int _simple_vsprintf(void* b, const char* fmt, va_list ap) {
  struct simple_string* s = b;
  va_list copy;

  va_copy(copy, ap);
  int n = vsnprintf(0, 0, fmt, copy);
  va_end(copy);

  if (n < 0 || simple_reserve(s, (size_t)n))
    return -1;

  vsnprintf(s->ptr, (size_t)n + 1, fmt, ap);
  s->ptr += n;
  return 0;
}

int _simple_sprintf(void* b, const char* fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  int r = _simple_vsprintf(b, fmt, ap);
  va_end(ap);
  return r;
}

int _simple_sappend(void* b, const char* str) {
  return _simple_sprintf(b, "%s", str);
}

void _simple_put(void* b, int fd) {
  struct simple_string* s = b;

  write(fd, s->buf, strlen(s->buf));
}

void _simple_putline(void* b, int fd) {
  _simple_put(b, fd);
  write(fd, "\n", 1);
}

int _simple_vdprintf(int fd, const char* fmt, va_list ap) {
  void* b = _simple_salloc();

  if (!b)
    return -1;

  int r = _simple_vsprintf(b, fmt, ap);

  if (r == 0)
    _simple_put(b, fd);
  _simple_sfree(b);
  return r;
}

int _simple_dprintf(int fd, const char* fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  int r = _simple_vdprintf(fd, fmt, ap);
  va_end(ap);
  return r;
}

/* The value of the variable in an environment array, 0 when it is not set. */
char* _simple_getenv(const char* const* envp, const char* name) {
  size_t n = strlen(name);

  for (; envp && *envp; envp++)
    if (!strncmp(*envp, name, n) && (*envp)[n] == '=')
      return (char*)*envp + n + 1;
  return 0;
}

/* ---- logging, signposts and XPC: nothing happens ---- */
void* os_log_create(const char* subsystem, const char* category) {
  static char log[16];

  (void)subsystem;
  (void)category;
  return log;
}

_Bool os_signpost_enabled(void* log) {
  (void)log;
  return 0;
}

uint64_t os_signpost_id_make_with_pointer(void* log, const void* ptr) {
  (void)log;
  return (uint64_t)(uintptr_t)ptr;
}

void _os_signpost_emit_with_name_impl(void* dso, ...) {
  (void)dso;
}

void* xpc_dictionary_create(const char* const* keys, void* const* values, size_t count) {
  static char dict[16];

  (void)keys;
  (void)values;
  (void)count;
  return dict;
}

void xpc_dictionary_set_bool(void* dict, const char* key, _Bool value) {
  (void)dict;
  (void)key;
  (void)value;
}

void xpc_dictionary_set_int64(void* dict, const char* key, int64_t value) {
  (void)dict;
  (void)key;
  (void)value;
}

void xpc_dictionary_set_string(void* dict, const char* key, const char* value) {
  (void)dict;
  (void)key;
  (void)value;
}
