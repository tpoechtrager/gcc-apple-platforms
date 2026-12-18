/* arm64_32: an image with chained fixups of the 32-bit pointer format (DYLD_CHAINED_PTR_32, watchOS 9 and
   later): rebased pointers (several chains in one page), bound imports in data, thread-local variables
   and a thread. The self test runs the prebuilt image chained32.arm64_32, which needs an ld64 with
   -fixup_chains (957 or later, the ld64 of the self test cannot link it):
     clang -target arm64_32-apple-watchos9.0 -isysroot WatchOS27.3.sdk -O2 -c chained32.c -o chained32.o
     ld -arch arm64_32 -platform_version watchos 9.0 27.3 -syslibroot WatchOS27.3.sdk -fixup_chains \
        chained32.o -lSystem -o chained32.arm64_32 */
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static int vals[12];
/* The pointers are 408 bytes apart, more than a chain can skip (31 * 4 bytes), so the page has several chain starts. */
struct item { const char *name; int *ref; char pad[400]; };
#define I(n) { "item" #n, &vals[n], { 0 } }
static struct item items[] = { I(0), I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), I(9), I(10), I(11) };

static int twice(int x) { return 2 * x; }
int (*fns[2])(int) = { twice, 0 };
size_t (*slen)(const char *) = strlen;       /* a bound import in data */
int (*putsp)(const char *) = puts;
const char *names[] = { "alpha", "beta", "gamma", "delta" };

__thread int tv = 41;
__thread const char *tp = "tls-pointer";
__thread int tarr[3] = { 1, 2, 3 };

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); failures++; } } while (0)

static void *thread_body(void *p)
{
  CHECK(tv == 41 && tarr[2] == 3 && strcmp(tp, "tls-pointer") == 0);
  tv = 7;
  return p;
}

int main(void)
{
  char buf[16];
  for (int i = 0; i < 12; i++) {
    snprintf(buf, sizeof buf, "item%d", i);
    CHECK(strcmp(items[i].name, buf) == 0);
    *items[i].ref = i * 3;
    CHECK(vals[i] == i * 3);
  }
  CHECK(fns[0](4) == 8 && fns[1] == 0);
  CHECK(slen("abcd") == 4);
  CHECK(strcmp(names[3], "delta") == 0);
  pthread_t t;
  pthread_create(&t, 0, thread_body, 0);
  pthread_join(t, 0);
  CHECK(tv == 41 && tp[0] == 't');
  putsp("chained32: done");
  return failures != 0;
}
