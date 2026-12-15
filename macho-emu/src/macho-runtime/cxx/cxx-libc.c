
/* The C library functions that a static libstdc++ refers to, for the C locale and one
   byte characters. */
#include <stddef.h>
#include <stdint.h>
typedef int wchar;
typedef int wint;
extern void abort(void);
extern void *memcpy(void*, const void*, size_t), *memmove(void*, const void*, size_t);
extern int strcmp(const char*, const char*);
extern size_t strlen(const char*);
extern char* strncpy(char*, const char*, size_t);
size_t __mb_cur_max = 1;

int __mb_cur_max_l(void* l) {
  return 1;
}

wint btowc(int c) {
  return c >= 0 && c < 128 ? c : -1;
}

int wctob(wint c) {
  return c >= 0 && c < 128 ? c : -1;
}

int fileno(void* f) {
  return -1;
}

size_t fread(void* p, size_t s, size_t n, void* f) {
  return 0;
}

int fseek(void* f, long o, int w) {
  return -1;
}

long ftell(void* f) {
  return -1;
}

int ioctl(int f, unsigned long r, ...) {
  return -1;
}

int poll(void* p, unsigned n, int t) {
  return -1;
}

wint getwc(void* f) {
  return -1;
}

wint putwc(wchar c, void* f) {
  return -1;
}

int ungetc(int c, void* f) {
  return -1;
}

wint ungetwc(wint c, void* f) {
  return -1;
}

int setvbuf(void* f, char* b, int m, size_t n) {
  return 0;
}

long writev(int f, const void* v, int n) {
  return -1;
}

char* setlocale(int c, const char* l) {
  return !l || !*l || !strcmp(l, "C") || !strcmp(l, "POSIX") ? "C" : 0;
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

size_t strftime(char* b, size_t n, const char* f, const void* t) {
  return 0;
}

int strerror_r(int e, char* b, size_t n) {
  strncpy(b, "error", n);
  return 0;
}

size_t mbrtowc(wchar* w, const char* s, size_t n, void* st) {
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

size_t wcrtomb(char* s, wchar c, void* st) {
  if (!s)
    return 1;
  if (c < 0 || c > 127)
    return (size_t)-1;
  *s = c;
  return 1;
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

size_t wcsxfrm(wchar* d, const wchar* s, size_t n) {
  size_t l = wcslen(s);

  if (n) {
    size_t k = l < n ? l : n - 1;
    memcpy(d, s, k * 4);
    d[k] = 0;
  }

  return l;
}

size_t wcsftime(wchar* b, size_t n, const wchar* f, const void* t) {
  return 0;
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

/* What a dynamic libstdc++ imports in addition: the C locale only, and no character set conversion
   (iconv_open fails). */
static int dummy_locale;

void* newlocale(int mask, const char* name, void* base) {
  if (name && strcmp(name, "C") && strcmp(name, "POSIX") && *name)
    return 0;

  return &dummy_locale;
}

void freelocale(void* l) {}

char* nl_langinfo_l(int item, void* l) {
  return "US-ASCII";
}

char* strerror(int e) {
  return "error";
}

void* iconv_open(const char* t, const char* f) {
  return (void*)-1;
}

size_t iconv(void* c, char** i, size_t* il, char** o, size_t* ol) {
  return (size_t)-1;
}

int iconv_close(void* c) {
  return 0;
}
