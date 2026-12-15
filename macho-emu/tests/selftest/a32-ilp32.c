/* arm64_32 (ILP32 on AArch64): 4 byte pointers, long and size_t, 8 byte long long and double. Variable
   arguments are packed on the stack by their size (4 and 8 byte slots, 8 byte alignment for the 8 byte ones),
   a va_list is one pointer. Structures that hold pointers are passed and returned by value. */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct two { void *p; long l; };
struct mix { char c; long long ll; void *p; };

static long long sum(int n, ...)
{
  va_list ap;
  long long s = 0;
  int i;
  va_start(ap, n);
  for (i = 0; i < n; i++)
    {
      switch (i % 5)
	{
	case 0: s += va_arg(ap, int); break;
	case 1: s += va_arg(ap, long); break;
	case 2: s += va_arg(ap, long long); break;
	case 3: s += (long long) va_arg(ap, double); break;
	default: s += (uintptr_t) va_arg(ap, void *); break;
	}
    }
  va_end(ap);
  return s;
}

static struct two swap(struct two t)
{
  struct two r = { (void *) (uintptr_t) t.l, (long) (uintptr_t) t.p };
  return r;
}

/* The address of the argument area: what the callee sees of the stack slots. */
static ptrdiff_t slots(int n, ...)
{
  va_list ap;
  char *a, *b;
  va_start(ap, n);
  a = (char *) ap;
  (void) va_arg(ap, int);
  (void) va_arg(ap, int);
  (void) va_arg(ap, long long);
  b = (char *) ap;
  va_end(ap);
  return b - a;
}

int main(void)
{
  struct two t = { (void *) 0x1000, 0x2000 }, s;
  char *p;
  if (sizeof(void *) != 4 || sizeof(long) != 4 || sizeof(size_t) != 4 || sizeof(ptrdiff_t) != 4) return 1;
  if (sizeof(long long) != 8 || sizeof(double) != 8 || sizeof(long double) != 8) return 2;
  if (sizeof(struct mix) != 24 || offsetof(struct mix, p) != 16) return 3;
  if (sum(10, 1, 2L, 3LL, 4.0, (void *) 5, 6, 7L, 8LL, 9.0, (void *) 10) != 55) return 4;
  s = swap(t);
  if ((uintptr_t) s.p != 0x2000 || (uintptr_t) s.l != 0x1000) return 5;
  /* int, int, long long: 4 + 4 + 8 bytes */
  if (slots(0, 1, 2, 3LL) != 16) return 6;
  p = malloc(1);
  if (!p || (uintptr_t) p & 15) return 7;
  if ((unsigned long long) (uintptr_t) p >> 32) return 8;
  printf("%zu %p %ld %lld\n", sizeof(void *), (void *) 0x1234, -5L, 1LL << 40);
  free(p);
  return 0;
}
