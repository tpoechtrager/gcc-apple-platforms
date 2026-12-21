/* The heap of the guest: 3 GB in blocks of 64 MB (64-bit guests; 32-bit ones get 512 MB in blocks of 16 MB),
   freed and allocated again. Memory that is freed must be reused: the second round has to lie in the range of
   the first one. Then munmap of a part of a block, and threads that allocate and free big and small blocks. */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#define BIG (sizeof(void*) == 8)
#define BLOCK ((size_t) (BIG ? 64 : 16) << 20)
#define NBLOCKS (BIG ? 48 : 32)
static int errors;
static void fail(const char* what)
{
  fprintf(stderr, "bigheap: %s\n", what);
  errors++;
}
/* A mark at the start, in the middle and at the end of each block (and every 4 MB between, so that many pages are
   really backed). */
static void mark(unsigned char* p, size_t n, unsigned char v)
{
  for (size_t i = 0; i < n; i += 4 << 20)
    p[i] = v;
  p[n / 2] = p[n - 1] = v;
}
static int marked(unsigned char* p, size_t n, unsigned char v)
{
  for (size_t i = 0; i < n; i += 4 << 20)
    if (p[i] != v)
      return 0;
  return p[n / 2] == v && p[n - 1] == v;
}
/* SLACK: bytes beyond the range of the first round that are allowed (chunks of small blocks that malloc keeps). */
static void round_trip(unsigned char** b, uintptr_t* lo, uintptr_t* hi, int first, size_t slack)
{
  for (int i = 0; i < NBLOCKS; i++)
    {
      b[i] = malloc(BLOCK);
      if (!b[i])
        {
          fail("malloc of a block failed");
          return;
        }
      mark(b[i], BLOCK, (unsigned char) (i + 1));
      uintptr_t a = (uintptr_t) b[i];
      if (first)
        {
          if (a < *lo)
            *lo = a;
          if (a + BLOCK > *hi)
            *hi = a + BLOCK;
        }
      else if (a < *lo || a + BLOCK > *hi + slack)
        fail("second round lies outside the first one: memory was not reused");
    }
  for (int i = 0; i < NBLOCKS; i++)
    if (b[i] && !marked(b[i], BLOCK, (unsigned char) (i + 1)))
      fail("contents of a block changed");
  for (int i = 0; i < NBLOCKS; i++)
    free(b[i]);
}
static void* work(void* arg)
{
  unsigned x = (unsigned) (long) arg * 2654435761u + 1;
  void* keep[8] = {0};
  for (int i = 0; i < 60; i++)
    {
      x = x * 1103515245u + 12345u;
      int k = (int) ((x >> 8) % 8);
      free(keep[k]);
      size_t n = (x >> 4) % 4 == 0 ? (size_t) 300000 + (x >> 12) % 3000000 : (x >> 12) % 5000;
      keep[k] = malloc(n + 1);
      if (!keep[k])
        {
          fail("thread malloc failed");
          return 0;
        }
      memset(keep[k], k + 1, n + 1);
    }
  for (int k = 0; k < 8; k++)
    free(keep[k]);
  return 0;
}
int main(void)
{
  unsigned char* b[64];
  uintptr_t lo = ~(uintptr_t) 0, hi = 0;
  round_trip(b, &lo, &hi, 1, 0);
  round_trip(b, &lo, &hi, 0, 0);
  if (BIG && hi - lo < (size_t) NBLOCKS * BLOCK)
    fail("range too small");

  /* munmap of the middle of a mapping, and of a mapping as a whole; the pages go back to the allocator. */
  size_t pg = 1 << 16; /* a multiple of the page size of every guest */
  unsigned char* m = mmap(0, 8 * pg, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
  if (m == MAP_FAILED)
    fail("mmap");
  else
    {
      memset(m, 1, 8 * pg);
      if (munmap(m + 2 * pg, 3 * pg))
        fail("munmap of the middle");
      m[0] = m[8 * pg - 1] = 2;
      unsigned char* n = mmap(0, 3 * pg, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
      if (n == MAP_FAILED)
        fail("mmap into the hole");
      else
        {
          memset(n, 3, 3 * pg);
          if (n == m + 2 * pg && (m[2 * pg - 1] != 1 || m[5 * pg] != 1))
            fail("the neighbours of a reused hole changed");
          munmap(n, 3 * pg);
        }
      munmap(m, 2 * pg);
      munmap(m + 5 * pg, 3 * pg);
    }

  pthread_t t[4];
  for (long i = 0; i < 4; i++)
    if (pthread_create(&t[i], 0, work, (void*) (i + 1)))
      return 2;
  for (int i = 0; i < 4; i++)
    pthread_join(t[i], 0);

  /* After all that the first round must still fit, except for a few chunks of small blocks. */
  round_trip(b, &lo, &hi, 0, 4 * BLOCK);
  printf("bigheap: %d blocks of %zu MB, range %zu MB\n", NBLOCKS, BLOCK >> 20, (size_t) ((hi - lo) >> 20));
  return errors ? 1 : 0;
}
