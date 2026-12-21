
/* The C library functions that the C++ libraries (libstdc++, libc++) of arm64 programs refer to, for
   the C locale and one byte characters. Files do not exist. The locale arguments are ignored. */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef int wchar;
typedef int wint;
typedef void* locale_t_;
extern int vsnprintf(char*, size_t, const char*, va_list);
extern int atexit(void (*)(void));
extern unsigned long long strtoull(const char*, char**, int);
extern long long strtoll(const char*, char**, int);
extern int __maskrune(int, unsigned long);
extern int __tolower(int), __toupper(int);

#if !defined(__arm__) /* the 32-bit ARM variants get these from cxx.c and clang-unsupported.c */
void* __dso_handle;

#include "cxa-atexit.h"

#endif
extern void _tlv_atexit(void (*)(void*), void*);

/* As libSystem does it: the destructor runs when the thread ends. */
int __cxa_thread_atexit(void (*f)(void*), void* arg, void* dso) {
  (void)dso;
  _tlv_atexit(f, arg);
  return 0;
}

#if !defined(__arm__) /* the 32-bit ARM variants get these from cxx.c and clang-unsupported.c */
extern void* emu_aligned(size_t, size_t);

void* aligned_alloc(size_t align, size_t size) {
  return emu_aligned(align, size);
}

int posix_memalign(void** p, size_t align, size_t size) {
  if (align < sizeof(void*) || (align & (align - 1)))
    return 22;
  void* q = emu_aligned(align, size);

  if (!q)
    return 12;
  *p = q;
  return 0;
}

#endif
static int dummy_locale;

void* newlocale(int mask, const char* name, void* base) {
  (void)mask;
  (void)base;

  if (name && strcmp(name, "C") && strcmp(name, "POSIX") && *name)
    return 0;
  return &dummy_locale;
}

void freelocale(void* l) {
  (void)l;
}

void* uselocale(void* l) {
  (void)l;
  return &dummy_locale;
}

char* setlocale(int c, const char* l) {
  (void)c;
  return !l || !*l || !strcmp(l, "C") || !strcmp(l, "POSIX") ? "C" : 0;
}

/* struct lconv of Darwin: ten strings, then fourteen char fields. */
struct lconv {
  char *decimal_point, *thousands_sep, *grouping, *int_curr_symbol, *currency_symbol,
      *mon_decimal_point, *mon_thousands_sep, *mon_grouping, *positive_sign, *negative_sign;
  char f[14];
};
static struct lconv lc = {".",
                          "",
                          "",
                          "",
                          "",
                          "",
                          "",
                          "",
                          "",
                          "",
                          {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127}};

struct lconv* localeconv(void) {
  return &lc;
}

struct lconv* localeconv_l(void* l) {
  (void)l;
  return &lc;
}

int ___mb_cur_max_l(void* l) {
  (void)l;
  return 1;
}

int __maskrune_l(int c, unsigned long f, void* l) {
  (void)l;
  return __maskrune(c, f);
}

int ___tolower_l(int c, void* l) {
  (void)l;
  return __tolower(c);
}

int ___toupper_l(int c, void* l) {
  (void)l;
  return __toupper(c);
}

wint btowc(int c) {
  return c >= 0 && c < 128 ? c : -1;
}

wint btowc_l(int c, void* l) {
  (void)l;
  return btowc(c);
}

int wctob(wint c) {
  return c >= 0 && c < 128 ? c : -1;
}

int wctob_l(wint c, void* l) {
  (void)l;
  return wctob(c);
}

size_t mbrtowc(wchar* w, const char* s, size_t n, void* st) {
  (void)st;

  if (!s)
    return 0;
  if (!n)
    return (size_t)-2;
  if (*(signed char*)s < 0)
    return (size_t)-1;
  if (w)
    *w = *s;
  return *s != 0;
}

size_t mbrtowc_l(wchar* w, const char* s, size_t n, void* st, void* l) {
  (void)l;
  return mbrtowc(w, s, n, st);
}

size_t mbrlen_l(const char* s, size_t n, void* st, void* l) {
  (void)l;
  return mbrtowc(0, s, n, st);
}

int mbtowc_l(wchar* w, const char* s, size_t n, void* l) {
  (void)l;
  return s ? (int)mbrtowc(w, s, n, 0) : 0;
}

size_t wcrtomb(char* s, wchar c, void* st) {
  (void)st;

  if (!s)
    return 1;
  if (c < 0 || c > 127)
    return (size_t)-1;
  *s = c;
  return 1;
}

size_t wcrtomb_l(char* s, wchar c, void* st, void* l) {
  (void)l;
  return wcrtomb(s, c, st);
}

size_t mbsnrtowcs_l(wchar* d, const char** s, size_t nms, size_t len, void* st, void* l) {
  size_t i = 0;
  (void)st;
  (void)l;

  for (; i < nms && (!d || i < len); i++) {
    unsigned char c = (*s)[i];

    if (c > 127) {
      *s += i;
      return (size_t)-1;
    }

    if (d)
      d[i] = c;
    if (!c) {
      if (d)
        *s = 0;
      return i;
    }
  }
  *s += i;
  return i;
}

size_t mbsrtowcs_l(wchar* d, const char** s, size_t len, void* st, void* l) {
  return mbsnrtowcs_l(d, s, (size_t)-1, len, st, l);
}

size_t wcsnrtombs_l(char* d, const wchar** s, size_t nwc, size_t len, void* st, void* l) {
  size_t i = 0;
  (void)st;
  (void)l;

  for (; i < nwc && (!d || i < len); i++) {
    wchar c = (*s)[i];

    if (c < 0 || c > 127) {
      *s += i;
      return (size_t)-1;
    }

    if (d)
      d[i] = c;
    if (!c) {
      if (d)
        *s = 0;
      return i;
    }
  }
  *s += i;
  return i;
}

size_t wcslen(const wchar* s) {
  size_t n = 0;

  while (s[n])
    n++;
  return n;
}

int wcscoll(const wchar* a, const wchar* b) {
  while (*a && *a == *b)
    a++, b++;

  return *a - *b;
}

int wcscoll_l(const wchar* a, const wchar* b, void* l) {
  (void)l;
  return wcscoll(a, b);
}

size_t wcsxfrm(wchar* d, const wchar* s, size_t n) {
  size_t l = wcslen(s);

  if (n) {
    size_t k = l < n ? l : n - 1;
    memcpy(d, s, k * 4);
    d[k] = 0;
  }

  return l;
}

size_t wcsxfrm_l(wchar* d, const wchar* s, size_t n, void* l) {
  (void)l;
  return wcsxfrm(d, s, n);
}

wchar* wmemchr(const wchar* s, wchar c, size_t n) {
  for (; n; n--, s++)
    if (*s == c)
      return (wchar*)s;

  return 0;
}

int wmemcmp(const wchar* a, const wchar* b, size_t n) {
  for (; n; n--, a++, b++)
    if (*a != *b)
      return *a < *b ? -1 : 1;

  return 0;
}

wchar* wmemcpy(wchar* d, const wchar* s, size_t n) {
  return memcpy(d, s, n * 4);
}

wchar* wmemmove(wchar* d, const wchar* s, size_t n) {
  return memmove(d, s, n * 4);
}

wchar* wmemset(wchar* d, wchar c, size_t n) {
  for (size_t i = 0; i < n; i++)
    d[i] = c;

  return d;
}

int strcoll_l(const char* a, const char* b, void* l) {
  (void)l;
  return strcmp(a, b);
}

int strcoll(const char* a, const char* b) {
  return strcmp(a, b);
}

size_t strxfrm(char* d, const char* s, size_t n) {
  size_t l = strlen(s);

  if (n) {
    size_t k = l < n ? l : n - 1;
    memcpy(d, s, k);
    d[k] = 0;
  }

  return l;
}

size_t strxfrm_l(char* d, const char* s, size_t n, void* l) {
  (void)l;
  return strxfrm(d, s, n);
}

size_t strftime(char* b, size_t n, const char* f, const void* t) {
  (void)b;
  (void)n;
  (void)f;
  (void)t;
  return 0;
}

size_t strftime_l(char* b, size_t n, const char* f, const void* t, void* l) {
  (void)l;
  return strftime(b, n, f, t);
}

size_t wcsftime(wchar* b, size_t n, const wchar* f, const void* t) {
  (void)b;
  (void)n;
  (void)f;
  (void)t;
  return 0;
}

int strerror_r(int e, char* b, size_t n) {
  (void)e;
  strncpy(b, "error", n);
  return 0;
}

char* strerror(int e) {
  (void)e;
  return "error";
}

/* libc++'s text_encoding: the C locale has the ASCII code set. */
char* nl_langinfo_l(int item, void* l) {
  (void)item;
  (void)l;
  return "US-ASCII";
}

double strtod(const char* s, char** e) {
  const char* p = s;
  int neg = 0, any = 0, ex = 0;
  double v = 0;

  while (*p == ' ')
    p++;
  if (*p == '-' || *p == '+')
    neg = *p++ == '-';
  for (; *p >= '0' && *p <= '9'; p++, any = 1)
    v = v * 10 + (*p - '0');
  if (*p == '.')
    for (p++; *p >= '0' && *p <= '9'; p++, any = 1) {
      v = v * 10 + (*p - '0');
      ex--;
    }
  if (any && (*p == 'e' || *p == 'E')) {
    const char* q = p + 1;
    int n = 0, g = 0;

    if (*q == '-' || *q == '+')
      n = *q++ == '-';
    if (*q >= '0' && *q <= '9') {
      while (*q >= '0' && *q <= '9')
        g = g * 10 + (*q++ - '0');
      ex += n ? -g : g;
      p = q;
    }
  }

  for (; ex > 0; ex--)
    v *= 10;
  for (; ex < 0; ex++)
    v /= 10;
  if (e)
    *e = (char*)(any ? p : s);
  return neg ? -v : v;
}

float strtof(const char* s, char** e) {
  return strtod(s, e);
}

long double strtold(const char* s, char** e) {
  return strtod(s, e);
}

double strtod_l(const char* s, char** e, void* l) {
  (void)l;
  return strtod(s, e);
}

float strtof_l(const char* s, char** e, void* l) {
  (void)l;
  return strtod(s, e);
}

long double strtold_l(const char* s, char** e, void* l) {
  (void)l;
  return strtod(s, e);
}

/* Wide to narrow: the digits of a number are ASCII. */
static size_t narrow(const wchar* s, char* b, size_t n) {
  size_t i = 0;

  while (s[i] && i + 1 < n) {
    b[i] = s[i] > 127 ? '?' : s[i];
    i++;
  }

  b[i] = 0;
  return i;
}

#define WCS(name, type, call)                                                                      \
  type name(const wchar* s, wchar** e, int base) {                                                 \
    char b[128];                                                                                   \
    size_t n = narrow(s, b, sizeof b);                                                             \
    char* end;                                                                                     \
    type v = call;                                                                                 \
    if (e)                                                                                         \
      *e = (wchar*)s + (end - b);                                                                  \
    (void)n;                                                                                       \
    return v;                                                                                      \
  }
WCS(wcstol, long, (long)strtoll(b, &end, base))
WCS(wcstoul, unsigned long, (unsigned long)strtoull(b, &end, base))
WCS(wcstoll, long long, strtoll(b, &end, base))
WCS(wcstoull, unsigned long long, strtoull(b, &end, base))
#define WCSF(name, type)                                                                           \
  type name(const wchar* s, wchar** e) {                                                           \
    char b[128];                                                                                   \
    char* end;                                                                                     \
    narrow(s, b, sizeof b);                                                                        \
    type v = strtod(b, &end);                                                                      \
    if (e)                                                                                         \
      *e = (wchar*)s + (end - b);                                                                  \
    return v;                                                                                      \
  }
WCSF(wcstod, double)
WCSF(wcstof, float)
WCSF(wcstold, long double)

int snprintf_l(char* b, size_t n, void* l, const char* f, ...) {
  va_list ap;
  int r;
  (void)l;
  va_start(ap, f);
  r = vsnprintf(b, n, f, ap);
  va_end(ap);
  return r;
}

int asprintf_l(char** out, void* l, const char* f, ...) {
  va_list ap, ap2;
  int r;
  (void)l;
  va_start(ap, f);
  va_copy(ap2, ap);
  r = vsnprintf(0, 0, f, ap);
  *out = malloc(r + 1);
  if (*out)
    vsnprintf(*out, r + 1, f, ap2);
  va_end(ap);
  va_end(ap2);
  return r;
}

int swprintf(wchar* b, size_t n, const wchar* f, ...) {
  (void)b;
  (void)n;
  (void)f;
  return -1;
}

/* libc++ reads only pointers ("%p") with sscanf. */
int sscanf(const char* s, const char* f, ...) {
  va_list ap;
  unsigned long long v;
  char* end;
  va_start(ap, f);

  if (f[0] == '%' && f[1] == 'p') {
    void** p = va_arg(ap, void**);
    v = strtoull(s, &end, 16);

    if (end == s) {
      va_end(ap);
      return 0;
    }
    *p = (void*)(size_t)v;
    va_end(ap);
    return 1;
  }

  va_end(ap);
  return 0;
}

int catopen(const char* n, int f) {
  (void)n;
  (void)f;
  return -1;
}

char* catgets(int c, int s, int m, const char* d) {
  (void)c;
  (void)s;
  (void)m;
  return (char*)d;
}

int catclose(int c) {
  (void)c;
  return 0;
}

wint getwc(void* f) {
  (void)f;
  return -1;
}

wint fputwc(wchar c, void* f) {
  (void)c;
  (void)f;
  return -1;
}

wint ungetwc(wint c, void* f) {
  (void)c;
  (void)f;
  return -1;
}

/* The number of the thread: libc++abi tells a recursive initialization of a static from one in another thread by it. */
int pthread_mach_thread_np(void* t) {
  return (int)(unsigned long)t;
}

#if !defined(__arm__) /* the 32-bit ARM variants get these from cxx.c and clang-unsupported.c */
int sysctlbyname(const char* n, void* o, size_t* ol, void* nw, size_t nl) {
  (void)n;
  (void)o;
  (void)ol;
  (void)nw;
  (void)nl;
  return -1;
}

#endif
extern void *__stdinp, *__stdoutp, *__stderrp;

#if !defined(__arm__) /* the 32-bit ARM variants get these from cxx.c and clang-unsupported.c */
int isatty(int fd) {
  (void)fd;
  return 0;
}

#endif
/* A clock that advances by a microsecond for every reading. */
int clock_gettime(int clk, long* ts) {
  static long long ns =
      1000000LL * 1000000000LL; /* far from the 0 of gettimeofday: see pthread-stubs.c */
  (void)clk;
  ns += 1000;
  ts[0] = ns / 1000000000LL;
  ts[1] = ns % 1000000000LL;
  return 0;
}

/* libgomp calls clock_getres. */
int clock_getres(int clk, long* ts) {
  (void)clk;
  if (ts) {
    ts[0] = 0;
    ts[1] = 1;
  }
  return 0;
}

#if defined(__x86_64__)
/* The rounding mode functions of libm and nl_langinfo, which libstdc++ imports on x86_64 (on arm64 the SDK
   inlines the first two). The values are those of Darwin's <fenv.h> for x86_64 (the x87 control word). */
int fegetround(void) {
  unsigned short cw;

  __asm__ volatile("fnstcw %0" : "=m"(cw));
  return cw & 0xc00;
}

int fesetround(int r) {
  unsigned short cw;
  unsigned int mx;

  if (r & ~0xc00) {
    return 1;
  }

  __asm__ volatile("fnstcw %0" : "=m"(cw));
  cw = (unsigned short)((cw & ~0xc00) | r);
  __asm__ volatile("fldcw %0" : : "m"(cw));
  __asm__ volatile("stmxcsr %0" : "=m"(mx));
  mx = (mx & ~0x6000u) | ((unsigned)r << 3);
  __asm__ volatile("ldmxcsr %0" : : "m"(mx));
  return 0;
}

/* The "C" locale: only CODESET (0) has a value. */
char* nl_langinfo(int item) {
  return (char*)(item == 0 ? "US-ASCII" : "");
}
#endif

#if !defined(__arm__) /* the 32-bit ARM variants get these from cxx.c and clang-unsupported.c */
long sysconf(int n) {
  (void)n;
  return 1;
}

/* libc++ of a newer SDK looks up a symbol of the C++ library with dlopen to find the empty string of libstdc++. No library to open. */
void* dlopen(const char* p, int f) {
  (void)p;
  (void)f;
  return 0;
}

void* dlsym(void* h, const char* n) {
  (void)h;
  (void)n;
  return 0;
}

#endif
/* libstdc++ (GCC) links iconv for its locale code. No conversion exists: iconv_open fails. */
void* iconv_open(const char* t, const char* f) {
  (void)t;
  (void)f;
  return (void*)-1;
}

void* libiconv_open(const char* t, const char* f) {
  (void)t;
  (void)f;
  return (void*)-1;
}

size_t iconv(void* c, char** i, size_t* il, char** o, size_t* ol) {
  (void)c;
  (void)i;
  (void)il;
  (void)o;
  (void)ol;
  return (size_t)-1;
}

size_t libiconv(void* c, char** i, size_t* il, char** o, size_t* ol) {
  (void)c;
  (void)i;
  (void)il;
  (void)o;
  (void)ol;
  return (size_t)-1;
}

int iconv_close(void* c) {
  (void)c;
  return 0;
}

int libiconv_close(void* c) {
  (void)c;
  return 0;
}

/* Files and terminals do not exist for libstdc++'s stream code. */
int __mb_cur_max = 1;

int ioctl(int f, unsigned long r, ...) {
  (void)f;
  (void)r;
  return -1;
}

int poll(void* p, unsigned n, int t) {
  (void)p;
  (void)n;
  (void)t;
  return -1;
}

wint putwc(wchar c, void* f) {
  (void)c;
  (void)f;
  return -1;
}

long writev(int f, const void* v, int n) {
  (void)f;
  (void)v;
  (void)n;
  return -1;
}
