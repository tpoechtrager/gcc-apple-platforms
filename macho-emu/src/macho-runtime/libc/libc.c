
//@@shared
/* Small libc for the armv7 test emulator. Own code, no external sources.
   Built with the headers of the iPhoneOS SDK, so that macros and inline
   functions of the SDK (ctype, FILE, jmp_buf) match what is defined here. */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
size_t strnlen(const char*, size_t);
#include <ctype.h>
#include <runetype.h>
#include <setjmp.h>
#include <errno.h>
#include <unistd.h>
#include <sys/mman.h>
#include <math.h>
/* iPhoneOS 4.x SDK (armv6): macho-runtime/build.sh sets _DONT_USE_CTYPE_INLINE_, because there
   _EXTERNALIZE_CTYPE_INLINES_ would define the ctype inlines in every unit. */
#ifdef _DONT_USE_CTYPE_INLINE_
int __maskrune(int, unsigned long), __toupper(int), __tolower(int);

static inline int __istype(int c, unsigned long f) {
  return (c & ~0x7f) == 0 ? !!(_DefaultRuneLocale.__runetype[c] & f) : !!__maskrune(c, f);
}

static inline int __isctype(int c, unsigned long f) {
  return c < 0 || c >= 256 ? 0 : !!(_DefaultRuneLocale.__runetype[c] & f);
}
#endif

extern void __armv7run_exit(int) __attribute__((noreturn));
/* The destructors of the thread-local variables of the main thread run first (pthread-stubs.c). */
extern void emu_tlv_run_dtors(void);
/* Threads started by pthread_create that have not ended (pthread-stubs.c). */
extern volatile unsigned emu_threads;
extern void __armv7run_abort(void) __attribute__((noreturn));

/* Header before each block, 16 bytes on all targets.  size is the usable
   size (a multiple of 16) plus the BLK_* flags; next links free blocks.  */
struct blk {
  size_t size;
  struct blk* next;
} __attribute__((aligned(16)));

#define BLK_FREE 1
#define BLK_ALIGNED 2 /* emu_aligned result, next is the real block */
#define BLK_PURGED 4  /* free block above HEAP_CARVE whose pages madvise has released */
#define BLK_FLAGS 15
#define HEAP_SMALL 1024  /* 16 byte classes up to here */
#define HEAP_CARVE 0x20000 /* power of two classes up to here are cut from chunks */
#define HEAP_BIG 0x40000000 /* power of two classes up to here, then mmap */
#define HEAP_NBINS (HEAP_SMALL / 16 + 20)
#define HEAP_CHUNK 0x100000
#define HEAP_CACHE_MAX 0x40000000 /* free bytes that blocks above HEAP_CARVE may keep mapped */
#ifndef HEAP_DIRTY_MAX
#define HEAP_DIRTY_MAX 0x4000000 /* of these, bytes that may keep their pages */
#endif
#ifndef HEAP_DIRTY_THREAD
#define HEAP_DIRTY_THREAD 0x2000000 /* and further bytes per running thread of pthread_create */
#endif
#define HEAP_PURGE_ALIGN 0x4000 /* the largest page size of a guest */

struct sink {
  char* buf;        /* NULL: write to fd */
  size_t size, pos; /* buffer capacity and characters wanted so far */
  int fd;
  char tmp[256];
  int ntmp;
};

#define F_MINUS 1
#define F_PLUS 2
#define F_SPACE 4
#define F_ALT 8
#define F_ZERO 16

#define MAXATEXIT 64
extern struct blk *heap_bins[HEAP_NBINS], *heap_tails[HEAP_NBINS]; /* tails: the last block of a bin above HEAP_CARVE */
extern char *heap_cur, *heap_end;
extern size_t heap_in_use, heap_in_use_max;  /* of the blocks in use, for malloc_zone_statistics */
extern unsigned heap_blocks;
extern size_t heap_cached, heap_dirty; /* bytes of free blocks above HEAP_CARVE, and of those with pages */
extern void (*atexit_fn[MAXATEXIT])(void);
extern int atexit_n;
extern unsigned long rand_state;
extern char** environ_p;
extern char** environ;
int isalnum(int), isalpha(int), isblank(int), iscntrl(int), isdigit(int), isgraph(int),
    islower(int);
int isprint(int), ispunct(int), isspace(int), isupper(int), isxdigit(int), toupper(int),
    tolower(int);
extern int the_errno;
/* The locks of the C library (emu_lock): the heap, the atexit list, the environment, and the output of one
   printf or puts (so that the lines of two threads do not mix). */
extern volatile int heap_lock, atexit_lock, env_lock, stdio_lock;

//@@code
/* ---- string.h ---- */

void* memcpy(void* d, const void* s, size_t n) {
  unsigned char* a = d;
  const unsigned char* b = s;

  while (n--)
    *a++ = *b++;
  return d;
}

void* memmove(void* d, const void* s, size_t n) {
  unsigned char* a = d;
  const unsigned char* b = s;

  if (a < b)
    while (n--)
      *a++ = *b++;
  else
    while (n--)
      a[n] = b[n];

  return d;
}

void* memset(void* d, int c, size_t n) {
  unsigned char* a = d;

  while (n--)
    *a++ = (unsigned char)c;
  return d;
}

int memcmp(const void* x, const void* y, size_t n) {
  const unsigned char *a = x, *b = y;

  for (; n; n--, a++, b++)
    if (*a != *b)
      return *a - *b;

  return 0;
}

void* memchr(const void* s, int c, size_t n) {
  const unsigned char* p = s;

  for (; n; n--, p++)
    if (*p == (unsigned char)c)
      return (void*)p;

  return 0;
}

size_t strlen(const char* s) {
  size_t n = 0;

  while (s[n])
    n++;
  return n;
}

size_t strnlen(const char* s, size_t m) {
  size_t n = 0;

  while (n < m && s[n])
    n++;
  return n;
}

char* strcpy(char* d, const char* s) {
  char* r = d;

  while ((*d++ = *s++))
    ;
  return r;
}

char* strncpy(char* d, const char* s, size_t n) {
  size_t i = 0;

  for (; i < n && s[i]; i++)
    d[i] = s[i];
  for (; i < n; i++)
    d[i] = 0;

  return d;
}

char* strcat(char* d, const char* s) {
  strcpy(d + strlen(d), s);
  return d;
}

char* strncat(char* d, const char* s, size_t n) {
  char* e = d + strlen(d);

  while (n-- && *s)
    *e++ = *s++;
  *e = 0;
  return d;
}

int strcmp(const char* a, const char* b) {
  while (*a && *a == *b)
    a++, b++;

  return *(const unsigned char*)a - *(const unsigned char*)b;
}

int strncmp(const char* a, const char* b, size_t n) {
  for (; n; n--, a++, b++) {
    if (*a != *b)
      return *(const unsigned char*)a - *(const unsigned char*)b;
    if (!*a)
      break;
  }

  return 0;
}

char* strchr(const char* s, int c) {
  for (;; s++) {
    if (*s == (char)c)
      return (char*)s;
    if (!*s)
      return 0;
  }
}

char* strrchr(const char* s, int c) {
  const char* r = 0;

  for (;; s++) {
    if (*s == (char)c)
      r = s;
    if (!*s)
      return (char*)r;
  }
}

char* strstr(const char* h, const char* n) {
  size_t l = strlen(n);

  if (!l)
    return (char*)h;
  for (; *h; h++)
    if (*h == *n && !strncmp(h, n, l))
      return (char*)h;

  return 0;
}

size_t strspn(const char* s, const char* a) {
  size_t n = 0;

  while (s[n] && strchr(a, s[n]))
    n++;
  return n;
}

size_t strcspn(const char* s, const char* r) {
  size_t n = 0;

  while (s[n] && !strchr(r, s[n]))
    n++;
  return n;
}

char* strpbrk(const char* s, const char* a) {
  s += strcspn(s, a);
  return *s ? (char*)s : 0;
}

int strcasecmp(const char* a, const char* b) {
  while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
    a++, b++;

  return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

void bzero(void* p, size_t n) {
  memset(p, 0, n);
}

/* Clang for macOS calls __bzero for memset (p, 0, n). */
void __bzero(void* p, size_t n) {
  memset(p, 0, n);
}

void bcopy(const void* s, void* d, size_t n) {
  memmove(d, s, n);
}

/* ---- malloc ---- */

/* Size classes with one free list each, no coalescing.  Small blocks are
   cut from 1 MiB chunks.  Blocks above HEAP_CARVE get their own mmap and stay
   mapped on their free list for reuse (up to HEAP_CACHE_MAX bytes): a fresh
   mapping costs a page fault per page and a memfd in the loader.  Free blocks
   keep their pages up to HEAP_DIRTY_MAX bytes in total, plus HEAP_DIRTY_THREAD
   per running thread; further ones give them back with madvise (BLK_PURGED)
   and stay mapped.  Blocks above HEAP_BIG are mapped and unmapped for each
   call.  heap_lock protects the lists and the counters.  */

/* What malloc_zone_statistics reports: the usable size of the blocks in use. */
static void heap_account(size_t size) {
  heap_blocks++;
  heap_in_use += size;
  if (heap_in_use > heap_in_use_max)
    heap_in_use_max = heap_in_use;
}

/* Bin index for usable size n; *sz gets the class size.  */
static int heap_bin(size_t n, size_t* sz) {
  size_t c = 2 * HEAP_SMALL;
  int i = HEAP_SMALL / 16;

  if (n <= HEAP_SMALL) {
    *sz = n ? (n + 15) & ~(size_t)15 : 16;
    return *sz / 16 - 1;
  }
  while (c < n)
    c *= 2, i++;
  *sz = c;
  return i;
}

static void* heap_alloc(size_t n) {
  struct blk* b;
  size_t sz;
  int i;

  if (n > HEAP_BIG) {
    if (n > (size_t)-1 / 2)
      return 0;
    sz = (n + sizeof *b + 0xfff) & ~(size_t)0xfff;
    b = mmap(0, sz, 3, 0x1002, -1, 0);

    if ((intptr_t)b == -1 || !b)
      return 0;
    b->size = sz - sizeof *b;
    heap_account(b->size);
    return b + 1;
  }

  i = heap_bin(n, &sz);
  if ((b = heap_bins[i])) {
    heap_bins[i] = b->next;
    if (sz > HEAP_CARVE) {
      if (!b->next)
        heap_tails[i] = 0;
      heap_cached -= sz;
      if (!(b->size & BLK_PURGED))
        heap_dirty -= sz;
    }
    b->size = sz;
    heap_account(sz);
    return b + 1;
  }

  if (sz > HEAP_CARVE) {
    b = mmap(0, sz + sizeof *b, 3, 0x1002, -1, 0);

    if ((intptr_t)b == -1 || !b)
      return 0;
    b->size = sz;
    heap_account(sz);
    return b + 1;
  }

  if ((size_t)(heap_end - heap_cur) < sz + sizeof *b) {
    char* c = mmap(0, HEAP_CHUNK, 3, 0x1002, -1, 0);

    if ((intptr_t)c == -1 || !c)
      return 0;
    heap_cur = c;
    heap_end = c + HEAP_CHUNK;
  }

  b = (struct blk*)heap_cur;
  heap_cur += sz + sizeof *b;
  b->size = sz;
  heap_account(sz);
  return b + 1;
}

void* malloc(size_t n) {
  emu_lock(&heap_lock);
  void* p = heap_alloc(n);
  emu_unlock(&heap_lock);
  return p;
}

/* A second header before the aligned address points to the real block.  */
void* emu_aligned(size_t align, size_t size) {
  if (!align || (align & (align - 1)))
    return NULL;
  if (align <= 16)
    return malloc(size);
  if (size > SIZE_MAX - align)
    return NULL;
  char* p = malloc(size + align);

  if (!p || !((uintptr_t)p & (align - 1)))
    return p;
  struct blk* b = (struct blk*)p - 1;
  char* q = (char*)(((uintptr_t)p + align - 1) & -align);
  struct blk* r = (struct blk*)q - 1;
  r->size = ((b->size & ~(size_t)BLK_FLAGS) - (q - p)) | BLK_ALIGNED;
  r->next = b;
  return q;
}

void free(void* p) {
  struct blk* b;
  size_t sz, c;

  if (!p)
    return;
  b = (struct blk*)p - 1;

  if (b->size & BLK_ALIGNED)
    b = b->next;
  if (b->size & BLK_FREE)
    abort(); /* double free */
  emu_lock(&heap_lock);
  sz = b->size;
  b->size |= BLK_FREE;
  heap_blocks--;
  heap_in_use -= sz;

  if (sz > HEAP_BIG || (sz > HEAP_CARVE && heap_cached + sz > HEAP_CACHE_MAX)) {
    emu_unlock(&heap_lock);
    munmap(b, sz + sizeof *b);
    return;
  }

  if (sz > HEAP_CARVE) {
    heap_cached += sz;
    if (heap_dirty + sz > HEAP_DIRTY_MAX + (size_t)emu_threads * HEAP_DIRTY_THREAD) {
      /* The pages from the first boundary after the header to the last one before the end. */
      uintptr_t lo = ((uintptr_t)b + sizeof *b + HEAP_PURGE_ALIGN - 1) & ~(uintptr_t)(HEAP_PURGE_ALIGN - 1);
      uintptr_t hi = ((uintptr_t)b + sizeof *b + sz) & ~(uintptr_t)(HEAP_PURGE_ALIGN - 1);

      /* The block is on no list until it is purged.  With --native, madvise
         is a call of the loader (about 1 ms for 1 to 16 MB); under the lock
         it made the other threads wait.  */
      emu_unlock(&heap_lock);
      if (hi > lo)
        madvise((void*)lo, hi - lo, 4 /* MADV_DONTNEED of Darwin */);
      emu_lock(&heap_lock);
      b->size |= BLK_PURGED;
      /* At the end, so that malloc takes the blocks that have pages first. */
      int i = heap_bin(sz, &c);
      b->next = 0;
      if (heap_tails[i])
        heap_tails[i]->next = b;
      else
        heap_bins[i] = b;
      heap_tails[i] = b;
      emu_unlock(&heap_lock);
      return;
    }
    heap_dirty += sz;
  }
  int i = heap_bin(sz, &c);
  if (sz > HEAP_CARVE && !heap_bins[i])
    heap_tails[i] = b;
  b->next = heap_bins[i];
  heap_bins[i] = b;
  emu_unlock(&heap_lock);
}

/* Layout of malloc_statistics_t of <malloc/malloc.h>; the zone is ignored.  The
   emulator has no memory beyond the blocks, so size_allocated is the maximum of
   size_in_use.  */
struct emu_malloc_statistics {
  unsigned blocks_in_use;
  size_t size_in_use, max_size_in_use, size_allocated;
};

void malloc_zone_statistics(void* zone, struct emu_malloc_statistics* st) {
  (void)zone;
  st->blocks_in_use = heap_blocks;
  st->size_in_use = heap_in_use;
  st->max_size_in_use = heap_in_use_max;
  st->size_allocated = heap_in_use_max;
}

void* calloc(size_t a, size_t b) {
  size_t n;
  void* p;

  if (b && a > (size_t)-1 / b)
    return 0;
  n = a * b;
  p = malloc(n);

  if (p)
    memset(p, 0, n);
  return p;
}

/* The usable size of a block of malloc, and the size that a request of n bytes gets. */
size_t malloc_size(const void* p) {
  if (!p)
    return 0;

  const struct blk* b = (const struct blk*)p - 1;

  if (b->size & BLK_ALIGNED)
    b = b->next;
  return b->size & ~(size_t)BLK_FLAGS;
}

size_t malloc_good_size(size_t n) {
  size_t sz;

  if (n > HEAP_BIG)
    return ((n + sizeof(struct blk) + 0xfff) & ~(size_t)0xfff) - sizeof(struct blk);
  heap_bin(n, &sz);
  return sz;
}

void* realloc(void* p, size_t n) {
  struct blk* b;
  void* q;

  if (!p)
    return malloc(n);
  if (!n) {
    free(p);
    return 0;
  }

  b = (struct blk*)p - 1;
  if ((b->size & ~(size_t)BLK_FLAGS) >= n)
    return p;
  q = malloc(n);

  if (!q)
    return 0;
  memcpy(q, p, b->size & ~(size_t)BLK_FLAGS);
  free(p);
  return q;
}

/* ---- stdlib.h ---- */

int atexit(void (*f)(void)) {
  int r = -1;

  emu_lock(&atexit_lock);
  if (atexit_n != MAXATEXIT) {
    atexit_fn[atexit_n++] = f;
    r = 0;
  }
  emu_unlock(&atexit_lock);
  return r;
}

void exit(int status) {
  emu_tlv_run_dtors();
  for (;;) { /* a handler may register more; none runs under the lock */
    void (*f)(void);

    emu_lock(&atexit_lock);
    f = atexit_n ? atexit_fn[--atexit_n] : 0;
    emu_unlock(&atexit_lock);
    if (!f)
      break;
    f();
  }

  _exit(status);
}

void _exit(int status) {
  __armv7run_exit(status);
}

/* The loader binds every import at load time: a call of dyld's lazy binder is a bug. */
void dyld_stub_binder(void) {
  static const char m[] = "dyld_stub_binder called: the loader binds all imports at load time\n";
  write(2, m, sizeof m - 1);
  abort();
}

void abort(void) {
  __armv7run_abort();
}

int abs(int x) {
  return x < 0 ? -x : x;
}

long labs(long x) {
  return x < 0 ? -x : x;
}

long long llabs(long long x) {
  return x < 0 ? -x : x;
}

unsigned long long strtoull(const char* s, char** e, int base) {
  unsigned long long r = 0;
  int neg = 0, any = 0;

  while (isspace((unsigned char)*s))
    s++;
  if (*s == '-' || *s == '+')
    neg = *s++ == '-';
  if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
    s += 2, base = 16;
  else if (base == 0)
    base = s[0] == '0' ? 8 : 10;
  for (;; s++) {
    int d;

    if (*s >= '0' && *s <= '9')
      d = *s - '0';
    else if (*s >= 'a' && *s <= 'z')
      d = *s - 'a' + 10;
    else if (*s >= 'A' && *s <= 'Z')
      d = *s - 'A' + 10;
    else
      break;
    if (d >= base)
      break;
    r = r * base + d;
    any = 1;
  }

  if (e)
    *e = (char*)s;
  (void)any;
  return neg ? -r : r;
}

long long strtoll(const char* s, char** e, int b) {
  return (long long)strtoull(s, e, b);
}

unsigned long strtoul(const char* s, char** e, int b) {
  return (unsigned long)strtoull(s, e, b);
}

long strtol(const char* s, char** e, int b) {
  return (long)strtoull(s, e, b);
}

double atof(const char* s) {
  return strtod(s, 0);
}

int atoi(const char* s) {
  return (int)strtol(s, 0, 10);
}

long atol(const char* s) {
  return strtol(s, 0, 10);
}

long long atoll(const char* s) {
  return strtoll(s, 0, 10);
}

void srand(unsigned s) {
  rand_state = s;
}

int rand(void) {
  rand_state = rand_state * 1103515245 + 12345;
  return (int)((rand_state >> 1) & 0x7fffffff);
}

long random(void) {
  return rand();
}

void srandom(unsigned s) {
  srand(s);
}

static void swap_bytes(char* a, char* b, size_t n) {
  while (n--) {
    char t = *a;
    *a++ = *b;
    *b++ = t;
  }
}

void qsort(void* base, size_t n, size_t sz, int (*cmp)(const void*, const void*)) {
  char* b = base;
  size_t gap, i, j;

  for (gap = n / 2; gap; gap /= 2)
    for (i = gap; i < n; i++)
      for (j = i; j >= gap && cmp(b + (j - gap) * sz, b + j * sz) > 0; j -= gap)
        swap_bytes(b + (j - gap) * sz, b + j * sz, sz);
}

void* bsearch(const void* key, const void* base, size_t n, size_t sz,
              int (*cmp)(const void*, const void*)) {
  size_t lo = 0, hi = n;

  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    const char* p = (const char*)base + mid * sz;
    int c = cmp(key, p);

    if (!c)
      return (void*)p;
    if (c < 0)
      hi = mid;
    else
      lo = mid + 1;
  }

  return 0;
}

char* getenv(const char* name) {
  char** e;
  char* r = 0;
  size_t n = strlen(name);

  emu_lock(&env_lock);
  for (e = environ_p; e && *e; e++)
    if (!strncmp(*e, name, n) && (*e)[n] == '=') {
      r = *e + n + 1;
      break;
    }

  emu_unlock(&env_lock);
  /* The environment of a program starts empty (--env), but a program that looks for a tool (Clang for the linker)
     searches PATH: without a PATH of its own it gets the one that execvp uses. */
  if (!r && n == 4 && !strcmp(name, "PATH"))
    return "/usr/local/bin:/usr/bin:/bin";
  return r;
}

/* The initial environ is the array on the stack of the program: a change makes a new array (the old one and
   the replaced strings are not freed, as there is no way to tell where they came from). */
static int setenv_locked(const char* name, const char* value, int overwrite) {
  char **e, **v;
  char* s;
  size_t n, vl, count = 0;

  if (!name || !*name || strchr(name, '=')) {
    errno = EINVAL;
    return -1;
  }

  n = strlen(name);
  vl = strlen(value);

  for (e = environ; e && *e; e++, count++)
    if (!strncmp(*e, name, n) && (*e)[n] == '=')
      break;

  if (e && *e && !overwrite)
    return 0;
  s = malloc(n + vl + 2);

  if (!s) {
    errno = ENOMEM;
    return -1;
  }

  memcpy(s, name, n);
  s[n] = '=';
  memcpy(s + n + 1, value, vl + 1);

  if (e && *e) {
    *e = s;
    return 0;
  }

  v = malloc((count + 2) * sizeof(char*));

  if (!v) {
    errno = ENOMEM;
    return -1;
  }

  memcpy(v, environ, count * sizeof(char*));
  v[count] = s;
  v[count + 1] = 0;
  environ_p = environ = v;
  return 0;
}

int setenv(const char* name, const char* value, int overwrite) {
  emu_lock(&env_lock);
  int r = setenv_locked(name, value, overwrite);
  emu_unlock(&env_lock);
  return r;
}

int unsetenv(const char* name) {
  char **e, **o;
  size_t n;

  if (!name || !*name || strchr(name, '=')) {
    errno = EINVAL;
    return -1;
  }

  n = strlen(name);

  /* The array may be the one of the stack: shift the pointers in place. */
  emu_lock(&env_lock);
  for (e = o = environ; e && *e; e++)
    if (strncmp(*e, name, n) || (*e)[n] != '=')
      *o++ = *e;

  if (o)
    *o = 0;
  emu_unlock(&env_lock);
  return 0;
}

/* ---- ctype ---- */

static void init_ctype(void) {
  int c;

  for (c = 0; c < 256; c++) {
    unsigned t = 0;
    int lower = c >= 'a' && c <= 'z', upper = c >= 'A' && c <= 'Z';
    int digit = c >= '0' && c <= '9';
    int xd = digit || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');

    if (c >= 128)
      continue;
    if (lower || upper)
      t |= _CTYPE_A;
    if (lower)
      t |= _CTYPE_L;
    if (upper)
      t |= _CTYPE_U;
    if (digit)
      t |= _CTYPE_D;
    if (xd)
      t |= _CTYPE_X | (digit ? c - '0' : (c | 32) - 'a' + 10);
    if (c < 32 || c == 127)
      t |= _CTYPE_C;
    if (c == ' ' || (c >= 9 && c <= 13))
      t |= _CTYPE_S;
    if (c == ' ' || c == 9)
      t |= _CTYPE_B;
    if (c >= 32 && c < 127)
      t |= _CTYPE_R;
    if (c > 32 && c < 127)
      t |= _CTYPE_G;
    if (c > 32 && c < 127 && !lower && !upper && !digit)
      t |= _CTYPE_P;
    _DefaultRuneLocale.__runetype[c] = t;
    _DefaultRuneLocale.__maplower[c] = upper ? c + 32 : c;
    _DefaultRuneLocale.__mapupper[c] = lower ? c - 32 : c;
  }
}

int __maskrune(int c, unsigned long f) {
  return (c >= 0 && c < 256) ? (int)(_DefaultRuneLocale.__runetype[c] & f) : 0;
}

int __toupper(int c) {
  return (c >= 0 && c < 256) ? (int)_DefaultRuneLocale.__mapupper[c] : c;
}

int __tolower(int c) {
  return (c >= 0 && c < 256) ? (int)_DefaultRuneLocale.__maplower[c] : c;
}

/* ---- stdio ---- */

static void sink_flush(struct sink* s) {
  if (!s->buf && s->ntmp)
    write(s->fd, s->tmp, s->ntmp);
  s->ntmp = 0;
}

static void sink_put(struct sink* s, const char* p, size_t n) {
  size_t i;

  for (i = 0; i < n; i++) {
    if (s->buf) {
      if (s->pos + 1 < s->size)
        s->buf[s->pos] = p[i];
    } else {
      if (s->ntmp == (int)sizeof s->tmp)
        sink_flush(s);
      s->tmp[s->ntmp++] = p[i];
    }

    s->pos++;
  }
}

static void pad(struct sink* s, char c, int n) {
  while (n-- > 0)
    sink_put(s, &c, 1);
}

static void emit_num(struct sink* s, const char* sign, const char* prefix, const char* digits,
                     int ndig, int width, int prec, int flags) {
  int zeros = prec > ndig ? prec - ndig : 0;
  int len = (int)strlen(sign) + (int)strlen(prefix) + zeros + ndig;
  int sp = width > len ? width - len : 0;

  if (flags & F_ZERO && !(flags & F_MINUS) && prec < 0) {
    zeros += sp;
    sp = 0;
  }

  if (!(flags & F_MINUS))
    pad(s, ' ', sp);
  sink_put(s, sign, strlen(sign));
  sink_put(s, prefix, strlen(prefix));
  pad(s, '0', zeros);
  sink_put(s, digits, ndig);

  if (flags & F_MINUS)
    pad(s, ' ', sp);
}

static int utoa(char* end, unsigned long long v, int base, int upper) {
  const char* dg = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  int n = 0;

  if (!v)
    *--end = '0', n = 1;
  while (v) {
    *--end = dg[v % base];
    v /= base;
    n++;
  }

  return n;
}

static void emit_double(struct sink* s, double v, char conv, int width, int prec, int flags) {
  char lc = conv | 32;
  int upper = conv != lc;
  const char* sign = "";
  char digits[400];
  int nd = 0, neg = 0, e10 = 0, i;

  if (v != v) {
    emit_num(s, "", "", upper ? "NAN" : "nan", 3, width, -1, flags & ~F_ZERO);
    return;
  }

  if (v < 0 || (v == 0 && 1 / v < 0))
    neg = 1, v = -v;
  sign = neg ? "-" : (flags & F_PLUS) ? "+" : (flags & F_SPACE) ? " " : "";

  if (v > 1.7976931348623157e308) {
    emit_num(s, sign, "", upper ? "INF" : "inf", 3, width, -1, flags & ~F_ZERO);
    return;
  }

  if (prec < 0)
    prec = 6;
  if (lc == 'g' && prec == 0)
    prec = 1;
  if (lc == 'g') {
    double x = v;
    int ex = 0;
    double r = 0.5;

    while (x >= 10)
      x /= 10, ex++;
    while (x != 0 && x < 1)
      x *= 10, ex--;
    for (i = 1; i < prec; i++)
      r /= 10;
    if (x + r >= 10)
      ex++;
    lc = (ex < -4 || ex >= prec) ? 'e' : 'f';
    prec = lc == 'e' ? prec - 1 : prec - 1 - ex;

    if (prec < 0)
      prec = 0;
    conv = (char)(upper ? lc - 32 : lc);

    /* %g strips trailing zeros unless '#'. */
    flags |= 0x100;
  }

  if (lc == 'e' && v != 0) {
    while (v >= 10)
      v /= 10, e10++;
    while (v < 1)
      v *= 10, e10--;
  }

  {
    /* v now holds the value to print as I.FFFF (for 'f' the full value). */
    double ip = v, scale = 1;
    unsigned long long iv;
    char ibuf[24], fbuf[64];
    int ni, nf = prec > 60 ? 60 : prec;
    double frac;
    double half = 0.5;

    for (i = 0; i < nf; i++)
      half /= 10;
    v += half; /* round half up at the last digit */
    if (lc == 'e' && v >= 10)
      v /= 10, e10++;
    ip = v;

    if (ip >= 18446744073709551615.0) {
      /* Out of range of the integer path: print the leading digits. */
      ni = 0;

      while (ip >= 1e19)
        ip /= 10, scale *= 10, ni++;
      iv = (unsigned long long)ip;
      nd = utoa(ibuf + 24, iv, 10, 0);
      memcpy(digits, ibuf + 24 - nd, nd);

      for (i = 0; i < ni; i++)
        digits[nd++] = '0';
      frac = 0;
    } else {
      iv = (unsigned long long)ip;
      frac = ip - (double)iv;
      nd = utoa(ibuf + 24, iv, 10, 0);
      memcpy(digits, ibuf + 24 - nd, nd);
    }

    ni = nd;

    for (i = 0; i < nf; i++) {
      int d;
      frac *= 10;
      d = (int)frac;
      frac -= d;
      fbuf[i] = (char)('0' + d);
    }

    {
      int fl = nf;

      if (flags & 0x100 && !(flags & F_ALT))
        while (fl > 0 && fbuf[fl - 1] == '0')
          fl--;
      if (fl || (flags & F_ALT))
        digits[nd++] = '.';
      memcpy(digits + nd, fbuf, fl);
      nd += fl;
    }

    if (lc == 'e') {
      int ae = e10 < 0 ? -e10 : e10;
      digits[nd++] = upper ? 'E' : 'e';
      digits[nd++] = e10 < 0 ? '-' : '+';

      if (ae >= 100)
        digits[nd++] = (char)('0' + ae / 100);
      digits[nd++] = (char)('0' + ae / 10 % 10);
      digits[nd++] = (char)('0' + ae % 10);
    }

    (void)ni;
  }

  emit_num(s, sign, "", digits, nd, width, -1, flags);
}

static int vformat(struct sink* s, const char* f, va_list ap) {
  for (; *f; f++) {
    int flags = 0, width = 0, prec = -1, lng = 0;
    char c, nb[40];

    if (*f != '%') {
      sink_put(s, f, 1);
      continue;
    }

    f++;

    for (;; f++) {
      if (*f == '-')
        flags |= F_MINUS;
      else if (*f == '+')
        flags |= F_PLUS;
      else if (*f == ' ')
        flags |= F_SPACE;
      else if (*f == '#')
        flags |= F_ALT;
      else if (*f == '0')
        flags |= F_ZERO;
      else
        break;
    }

    if (*f == '*') {
      width = va_arg(ap, int);

      if (width < 0)
        flags |= F_MINUS, width = -width;
      f++;
    } else
      while (*f >= '0' && *f <= '9')
        width = width * 10 + *f++ - '0';
    if (*f == '.') {
      f++;
      prec = 0;

      if (*f == '*') {
        prec = va_arg(ap, int);
        f++;
      } else
        while (*f >= '0' && *f <= '9')
          prec = prec * 10 + *f++ - '0';
    }

    for (;; f++) {
      if (*f == 'l')
        lng += *(f + 1) == 'l' ? (f++, 2) : 1;
      else if (*f == 'h')
        lng -= 1;
      else if (*f == 'z' || *f == 't')
        lng = 1;
      else if (*f == 'j' || *f == 'q')
        lng = 2; /* Darwin q: long long */
      else if (*f == 'L')
        lng = 2;
      else
        break;
    }

    c = *f;
    if (!c)
      break;
    switch (c) {
      case '%':
        sink_put(s, "%", 1);
        break;

      case 'c': {
        char ch = (char)va_arg(ap, int);

        if (!(flags & F_MINUS))
          pad(s, ' ', width - 1);
        sink_put(s, &ch, 1);

        if (flags & F_MINUS)
          pad(s, ' ', width - 1);
      } break;
      case 's': {
        const char* str = va_arg(ap, const char*);
        int n;

        if (!str)
          str = "(null)";
        n = prec >= 0 ? (int)strnlen(str, prec) : (int)strlen(str);

        if (!(flags & F_MINUS))
          pad(s, ' ', width - n);
        sink_put(s, str, n);

        if (flags & F_MINUS)
          pad(s, ' ', width - n);
      } break;
      case 'd':
      case 'i': {
        long long v;
        unsigned long long u;
        int n;
        const char* sign;

        if (lng >= 2)
          v = va_arg(ap, long long);
        else if (lng == 1)
          v = va_arg(ap, long);
        else {
          v = va_arg(ap, int);

          if (lng == -1)
            v = (short)v;
          else if (lng <= -2)
            v = (signed char)v;
        }

        u = v < 0 ? 0 - (unsigned long long)v : (unsigned long long)v;
        sign = v < 0 ? "-" : (flags & F_PLUS) ? "+" : (flags & F_SPACE) ? " " : "";
        n = utoa(nb + 40, u, 10, 0);

        if (prec == 0 && v == 0)
          n = 0;
        emit_num(s, sign, "", nb + 40 - n, n, width, prec, flags);
      } break;
      case 'u':
      case 'x':
      case 'X':
      case 'o': {
        unsigned long long u;
        int n, base = c == 'o' ? 8 : c == 'u' ? 10 : 16;
        const char* prefix = "";

        if (lng >= 2)
          u = va_arg(ap, unsigned long long);
        else if (lng == 1)
          u = va_arg(ap, unsigned long);
        else {
          u = va_arg(ap, unsigned);

          if (lng == -1)
            u = (unsigned short)u;
          else if (lng <= -2)
            u = (unsigned char)u;
        }

        n = utoa(nb + 40, u, base, c == 'X');
        if (prec == 0 && u == 0)
          n = 0;
        if (flags & F_ALT && u)
          prefix = c == 'x' ? "0x" : c == 'X' ? "0X" : "";
        if (flags & F_ALT && c == 'o' && prec <= n && u)
          prec = n + 1;
        emit_num(s, "", prefix, nb + 40 - n, n, width, prec, flags);
      } break;
      case 'p': {
        unsigned long long u = (uintptr_t)va_arg(ap, void*);
        int n = utoa(nb + 40, u, 16, 0);
        emit_num(s, "", "0x", nb + 40 - n, n, width, prec, flags);
      } break;
      case 'f':
      case 'F':
      case 'e':
      case 'E':
      case 'g':
      case 'G':
        emit_double(s, va_arg(ap, double), c, width, prec, flags);
        break;

      case 'n':
        *va_arg(ap, int*) = (int)s->pos;
        break;

      default:
        sink_put(s, "%", 1);
        sink_put(s, &c, 1);
    }
  }

  return (int)s->pos;
}

static int fd_of(FILE* fp) {
  return fp->_file;
}

int vfprintf(FILE* fp, const char* f, va_list ap) {
  struct sink s;
  int r;
  s.buf = 0;
  s.size = s.pos = 0;
  s.ntmp = 0;
  s.fd = fd_of(fp);
  emu_lock(&stdio_lock);
  r = vformat(&s, f, ap);
  sink_flush(&s);
  emu_unlock(&stdio_lock);
  return r;
}

int vprintf(const char* f, va_list ap) {
  return vfprintf(stdout, f, ap);
}

int vsnprintf(char* b, size_t n, const char* f, va_list ap) {
  struct sink s;
  int r;
  s.buf = b;
  s.size = n;
  s.pos = 0;
  s.ntmp = 0;
  r = vformat(&s, f, ap);

  if (n)
    b[s.pos < n ? s.pos : n - 1] = 0;
  return r;
}

int vsprintf(char* b, const char* f, va_list ap) {
  return vsnprintf(b, (size_t)-1 >> 1, f, ap);
}

int printf(const char* f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vfprintf(stdout, f, ap);
  va_end(ap);
  return r;
}

int fprintf(FILE* fp, const char* f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vfprintf(fp, f, ap);
  va_end(ap);
  return r;
}

int sprintf(char* b, const char* f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vsnprintf(b, (size_t)-1 >> 1, f, ap);
  va_end(ap);
  return r;
}

int snprintf(char* b, size_t n, const char* f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vsnprintf(b, n, f, ap);
  va_end(ap);
  return r;
}

int fputc(int c, FILE* fp) {
  char ch = (char)c;
  write(fd_of(fp), &ch, 1);
  return (unsigned char)c;
}

int putc(int c, FILE* fp) {
  return fputc(c, fp);
}

int putchar(int c) {
  return fputc(c, stdout);
}

int fputs(const char* s, FILE* fp) {
  write(fd_of(fp), s, strlen(s));
  return 0;
}

int puts(const char* s) {
  emu_lock(&stdio_lock);
  fputs(s, stdout);
  fputc('\n', stdout);
  emu_unlock(&stdio_lock);
  return 0;
}

size_t fwrite(const void* p, size_t sz, size_t n, FILE* fp) {
  write(fd_of(fp), p, sz * n);
  return n;
}

int fflush(FILE* fp) {
  (void)fp;
  return 0;
}

#define SEOF 0x20 /* the flags that the SDK's feof and ferror macros test */
#define SERR 0x40

int fgetc(FILE* fp) {
  unsigned char c;
  ssize_t n;

  if (fp->_ur > 0) /* pushed back by ungetc (libc/posix-misc.c) */
    return fp->_ubuf[--fp->_ur];
  n = read(fp->_file, &c, 1);

  if (n == 1)
    return c;
  fp->_flags |= n == 0 ? SEOF : SERR;
  return EOF;
}

int feof(FILE* fp) {
  return (fp->_flags & SEOF) != 0;
}

int ferror(FILE* fp) {
  return (fp->_flags & SERR) != 0;
}

int getc(FILE* fp) {
  return fgetc(fp);
}

int getchar(void) {
  return fgetc(stdin);
}

/* ---- files: the loader passes open, close, read, write and lseek to the host ---- */

extern int __armv7run_open(const char*, int, int);

FILE* fopen(const char* path, const char* mode) {
  int fl = mode[0] == 'r'   ? 0
           : mode[0] == 'w' ? 0x601
                            : 0x209; /* O_CREAT|O_TRUNC|O_WRONLY, O_CREAT|O_APPEND|O_WRONLY */
  int fd;
  FILE* fp;

  if (mode[0] != 'r' && mode[0] != 'w' && mode[0] != 'a')
    return 0;
  if (strchr(mode, '+'))
    fl = (fl & ~3) | 2;
  fd = __armv7run_open(path, fl, 0666);

  if (fd < 0)
    return 0;
  fp = malloc(sizeof(FILE));

  if (!fp) {
    close(fd);
    return 0;
  }

  memset(fp, 0, sizeof(FILE));
  fp->_file = fd;
  return fp;
}

FILE* fdopen(int fd, const char* mode) {
  FILE* fp = malloc(sizeof(FILE));
  (void)mode;

  if (!fp)
    return 0;
  memset(fp, 0, sizeof(FILE));
  fp->_file = fd;
  return fp;
}

int fclose(FILE* fp) {
  int r = close(fp->_file);

  if (fp != stdin && fp != stdout && fp != stderr)
    free(fp);
  return r;
}

FILE* freopen(const char* path, const char* mode, FILE* fp) {
  FILE* n = fopen(path, mode);

  if (!n)
    return 0;
  close(fp->_file);
  fp->_file = n->_file;
  free(n);
  return fp;
}

int remove(const char* path) {
  return unlink(path);
}

char* tmpnam(char* s) {
  static char buf[64];
  static int n;
  char* p = buf;
  int pid = getpid(), i, len = 0;
  char tmp[16];

  if (s)
    p = s;
  strcpy(p, "/tmp/oc-emu-");
  p += strlen(p);

  for (i = pid; i; i /= 10)
    tmp[len++] = '0' + i % 10;
  while (len)
    *p++ = tmp[--len];
  *p++ = '.';
  int k = __atomic_fetch_add(&n, 1, __ATOMIC_RELAXED);
  *p++ = '0' + (k / 10) % 10;
  *p++ = '0' + k % 10;
  *p = 0;
  return s ? s : buf;
}

void perror(const char* s) {
  if (s && *s) {
    write(2, s, strlen(s));
    write(2, ": ", 2);
  }

  write(2, "error\n", 6);
}

/* Only %s, %d and whitespace in the format; enough for "%s" of the GCC tests. */
int fscanf(FILE* fp, const char* f, ...) {
  va_list ap;
  int n = 0, c;
  va_start(ap, f);

  for (; *f; f++) {
    if (*f == '%' && (f[1] == 's' || f[1] == 'd')) {
      char* d = va_arg(ap, char*);
      int neg = 0, v = 0, got = 0;

      while ((c = fgetc(fp)) == ' ' || c == '\t' || c == '\n')
        ;
      if (f[1] == 's') {
        while (c != EOF && c != ' ' && c != '\t' && c != '\n') {
          *d++ = (char)c;
          got = 1;
          c = fgetc(fp);
        }
        *d = 0;
      } else {
        if (c == '-') {
          neg = 1;
          c = fgetc(fp);
        }
        while (c >= '0' && c <= '9') {
          v = v * 10 + (c - '0');
          got = 1;
          c = fgetc(fp);
        }
        *(int*)d = neg ? -v : v;
      }

      if (c != EOF)
        lseek(fp->_file, -1, 1);
      if (!got)
        break;
      n++;
      f++;
    }
  }

  va_end(ap);
  return n;
}

/* ---- misc ---- */

/* The SDK headers turn memcpy and friends into these checked variants when
   optimizing. The object size is not checked here. */
void* __memcpy_chk(void* d, const void* s, size_t n, size_t os) {
  (void)os;
  return memcpy(d, s, n);
}

void* __memmove_chk(void* d, const void* s, size_t n, size_t os) {
  (void)os;
  return memmove(d, s, n);
}

void* __memset_chk(void* d, int c, size_t n, size_t os) {
  (void)os;
  return memset(d, c, n);
}

char* __strcpy_chk(char* d, const char* s, size_t os) {
  (void)os;
  return strcpy(d, s);
}

char* __strncpy_chk(char* d, const char* s, size_t n, size_t os) {
  (void)os;
  return strncpy(d, s, n);
}

char* __strcat_chk(char* d, const char* s, size_t os) {
  (void)os;
  return strcat(d, s);
}

char* __strncat_chk(char* d, const char* s, size_t n, size_t os) {
  (void)os;
  return strncat(d, s, n);
}

int __vsnprintf_chk(char* b, size_t n, int fl, size_t os, const char* f, va_list ap) {
  (void)fl;
  (void)os;
  return vsnprintf(b, n, f, ap);
}

int __vsprintf_chk(char* b, int fl, size_t os, const char* f, va_list ap) {
  (void)fl;
  (void)os;
  return vsprintf(b, f, ap);
}

int __snprintf_chk(char* b, size_t n, int fl, size_t os, const char* f, ...) {
  va_list ap;
  int r;
  (void)fl;
  (void)os;
  va_start(ap, f);
  r = vsnprintf(b, n, f, ap);
  va_end(ap);
  return r;
}

int __sprintf_chk(char* b, int fl, size_t os, const char* f, ...) {
  va_list ap;
  int r;
  (void)fl;
  (void)os;
  va_start(ap, f);
  r = vsprintf(b, f, ap);
  va_end(ap);
  return r;
}

int* __error(void) {
  extern int* emu_errno_ptr(void);
  return emu_errno_ptr();
}

void __assert_rtn(const char* fn, const char* file, int line, const char* expr) {
  fprintf(stderr, "Assertion failed: (%s), function %s, file %s, line %d.\n", expr, fn, file, line);
  abort();
}

void __stack_chk_fail(void) {
  fputs("stack smashing detected\n", stderr);
  abort();
}

void __clear_cache(void* b, void* e) {
  (void)b;
  (void)e;
}

void sys_icache_invalidate(void* p, size_t n) {
  (void)p;
  (void)n;
}

void sys_dcache_flush(void* p, size_t n) {
  (void)p;
  (void)n;
}

typedef long time_t_;

extern int emu_clock_ns(int id, uint64_t* ns);

/* With --fixed-clock both are 0. */
long time(long* t) {
  uint64_t ns = 0;
  long s;

  emu_clock_ns(0, &ns);
  s = (long)(ns / 1000000000u);
  if (t)
    *t = s;
  return s;
}

/* The CPU time of the process in microseconds (CLOCKS_PER_SEC is 1000000). */
long clock(void) {
  uint64_t ns = 0;

  emu_clock_ns(12, &ns);
  return (long)(ns / 1000);
}

int raise(int sig) {
  (void)sig;
  abort();
}

void (*signal(int sig, void (*h)(int)))(int) {
  (void)sig;
  (void)h;
  return 0;
}

/* ---- math (what the tests need; Clang inlines the rest) ---- */

double fabs(double x) {
  return __builtin_fabs(x);
}

float fabsf(float x) {
  return __builtin_fabsf(x);
}

double sqrt(double x) {
  return __builtin_sqrt(x);
}

float sqrtf(float x) {
  return __builtin_sqrtf(x);
}

double copysign(double x, double y) {
  return __builtin_copysign(x, y);
}

float copysignf(float x, float y) {
  return __builtin_copysignf(x, y);
}

double floor(double x) {
  double t;

  if (!(fabs(x) < 4503599627370496.0))
    return x;
  t = (double)(long long)x;
  return t > x ? t - 1 : t;
}

double ceil(double x) {
  double t;

  if (!(fabs(x) < 4503599627370496.0))
    return x;
  t = (double)(long long)x;
  return t < x ? t + 1 : t;
}

double trunc(double x) {
  if (!(fabs(x) < 4503599627370496.0))
    return x;

  return (double)(long long)x;
}

/* The SDK declares these as inline functions that are also needed out of line. */
int isalnum(int c) {
  return __istype(c, _CTYPE_A | _CTYPE_D);
}

int isalpha(int c) {
  return __istype(c, _CTYPE_A);
}

int isblank(int c) {
  return __istype(c, _CTYPE_B);
}

int iscntrl(int c) {
  return __istype(c, _CTYPE_C);
}

int isdigit(int c) {
  return __isctype(c, _CTYPE_D);
}

int isgraph(int c) {
  return __istype(c, _CTYPE_G);
}

int islower(int c) {
  return __istype(c, _CTYPE_L);
}

int isprint(int c) {
  return __istype(c, _CTYPE_R);
}

int ispunct(int c) {
  return __istype(c, _CTYPE_P);
}

int isspace(int c) {
  return __istype(c, _CTYPE_S);
}

int isupper(int c) {
  return __istype(c, _CTYPE_U);
}

int isxdigit(int c) {
  return __isctype(c, _CTYPE_X);
}

int toupper(int c) {
  return __toupper(c);
}

int tolower(int c) {
  return __tolower(c);
}

void memset_pattern4(void* d, const void* p, size_t n) {
  size_t i;

  for (i = 0; i < n; i++)
    ((char*)d)[i] = ((const char*)p)[i & 3];
}

void memset_pattern8(void* d, const void* p, size_t n) {
  size_t i;

  for (i = 0; i < n; i++)
    ((char*)d)[i] = ((const char*)p)[i & 7];
}

void memset_pattern16(void* d, const void* p, size_t n) {
  size_t i;

  for (i = 0; i < n; i++)
    ((char*)d)[i] = ((const char*)p)[i & 15];
}

double fmax(double x, double y) {
  return x != x ? y : y != y ? x : x > y ? x : y;
}

double fmin(double x, double y) {
  return x != x ? y : y != y ? x : x < y ? x : y;
}

float fmaxf(float x, float y) {
  return x != x ? y : y != y ? x : x > y ? x : y;
}

float fminf(float x, float y) {
  return x != x ? y : y != y ? x : x < y ? x : y;
}

int ilogb(double x) {
  union {
    double d;
    unsigned long long u;
  } v;

  int e;
  if (x != x)
    return -2147483647 - 1;
  if (x == 0)
    return -2147483647 - 1;
  v.d = x;
  e = (int)((v.u >> 52) & 0x7ff);

  if (e == 0x7ff)
    return 2147483647;
  if (e == 0) {
    e = -1022;

    for (v.u <<= 12; !(v.u >> 63); v.u <<= 1)
      e--;
    return e;
  }

  return e - 1023;
}

int ilogbf(float x) {
  return ilogb(x);
}

int ilogbl(long double x) {
  return ilogb(x);
}

long double fmaxl(long double x, long double y) {
  return fmax(x, y);
}

long double fminl(long double x, long double y) {
  return fmin(x, y);
}

/* Natural logarithm and exponential by argument reduction and series.  Good
   to about 1e-15, which is what the tests need.  */
double log(double x) {
  union {
    double d;
    unsigned long long u;
  } v;

  int e, i;
  double f, s, t, r;

  if (x != x || x < 0)
    return (x - x) / 0.0;
  if (x == 0)
    return -1.0 / 0.0;
  if (x > 1.7976931348623157e308)
    return x;
  v.d = x;
  e = (int)((v.u >> 52) & 0x7ff);

  if (e == 0) {
    v.d = x * 18014398509481984.0;
    e = (int)((v.u >> 52) & 0x7ff) - 54;
  }

  e -= 1023;
  v.u = (v.u & 0x000fffffffffffffULL) | 0x3ff0000000000000ULL;
  f = v.d;

  if (f > 1.4142135623730951)
    f /= 2, e++;
  s = (f - 1) / (f + 1);
  t = s * s;
  r = 0;

  for (i = 41; i >= 1; i -= 2)
    r = r * t + 1.0 / i;
  return 2 * s * r + e * 0.6931471805599453;
}

double exp(double x) {
  int n, i;
  double r, t;

  union {
    double d;
    unsigned long long u;
  } v;

  if (x != x)
    return x;
  if (x > 709.78)
    return 1.0 / 0.0;
  if (x < -745.2)
    return 0;
  n = (int)(x / 0.6931471805599453 + (x < 0 ? -0.5 : 0.5));
  r = x - n * 0.6931471805599453;
  t = 1;

  for (i = 30; i >= 1; i--)
    t = 1 + r * t / i;
  if (n < -1000) {
    n += 100;
    t *= 7.888609052210118e-31;
  }

  v.u = (unsigned long long)(n + 1023) << 52;
  return t * v.d;
}

/* Taylor series after a reduction to [-pi, pi]; good to about 1e-14 for |x| up to 1e6. */
double sin(double x) {
  const double two_pi = 6.283185307179586476925286766559;
  double x2, term, sum;
  int i;

  if (x != x || x - x != 0)
    return x - x;
  x -= two_pi * floor(x / two_pi + 0.5);
  x2 = x * x;
  term = sum = x;

  for (i = 1; i < 14; i++) {
    term *= -x2 / ((2 * i) * (2 * i + 1));
    sum += term;
  }

  return sum;
}

double pow(double x, double y) {
  if (y == 0)
    return 1;
  if (y == (double)(int)y && y >= -1024 && y <= 1024) {
    int n = (int)y;
    double r = 1, b = x;
    unsigned u = n < 0 ? -(unsigned)n : (unsigned)n;

    while (u) {
      if (u & 1)
        r *= b;
      b *= b;
      u >>= 1;
    }

    return n < 0 ? 1 / r : r;
  }

  if (x < 0)
    return (x - x) / 0.0;
  if (x == 0)
    return y > 0 ? 0 : 1.0 / 0.0;

  return exp(y * log(x));
}

/* ---- startup ---- */

void __libc_init(void* sp) {
  uintptr_t* w = sp;
  int argc = w[0];
  environ_p = environ = (char**)(w + 1 + argc + 1);
  init_ctype();
}

//@@data
volatile int heap_lock, atexit_lock, env_lock, stdio_lock;
struct blk *heap_bins[HEAP_NBINS], *heap_tails[HEAP_NBINS];
char *heap_cur, *heap_end;
size_t heap_in_use, heap_in_use_max, heap_cached, heap_dirty;
unsigned heap_blocks;
void (*atexit_fn[MAXATEXIT])(void);
int atexit_n;
unsigned long rand_state = 1;
char** environ_p;
char** environ;
_RuneLocale _DefaultRuneLocale;
static FILE files[3] = {{._file = 0}, {._file = 1}, {._file = 2}};
FILE* __stdinp = &files[0];
FILE* __stdoutp = &files[1];
FILE* __stderrp = &files[2];
int the_errno;
uintptr_t __stack_chk_guard = 0x2a3b4c00;
