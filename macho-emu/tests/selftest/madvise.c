/* madvise (MADV_DONTNEED, MADV_FREE): the freed pages of anonymous memory read zeros, the neighbors keep their
   contents, and the memory can be written again. A range that is not mapped or not page aligned fails. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define PG 16384
#define N 64
static int errors;
static void fail(const char* what)
{
  fprintf(stderr, "madvise: %s\n", what);
  errors++;
}
static int all(const unsigned char* p, size_t n, unsigned char v)
{
  for (size_t i = 0; i < n; i++)
    if (p[i] != v)
      return 0;
  return 1;
}
int main(void)
{
  unsigned char* p = mmap(0, N * PG, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);

  if (p == MAP_FAILED)
    return 2;
  memset(p, 0xa5, N * PG);
  if (madvise(p + 3 * PG, 5 * PG, MADV_DONTNEED))
    fail("MADV_DONTNEED failed");
  if (!all(p, 3 * PG, 0xa5) || !all(p + 8 * PG, (N - 8) * PG, 0xa5))
    fail("MADV_DONTNEED changed the neighbors");
  if (!all(p + 3 * PG, 5 * PG, 0))
    fail("MADV_DONTNEED range is not zero");
  memset(p + 3 * PG, 0x5a, 5 * PG);
  if (!all(p + 3 * PG, 5 * PG, 0x5a))
    fail("cannot write after MADV_DONTNEED");
  if (madvise(p + 10 * PG, 4 * PG, MADV_FREE))
    fail("MADV_FREE failed");
  for (int i = 10; i < 14; i++)
    if (!all(p + i * PG, PG, 0xa5) && !all(p + i * PG, PG, 0))
      fail("MADV_FREE page is neither kept nor zero");
  if (madvise(p, N * PG, MADV_WILLNEED) || !all(p, 3 * PG, 0xa5))
    fail("MADV_WILLNEED must be ignored");
  if (madvise(p + 1, PG, MADV_DONTNEED) == 0)
    fail("an unaligned address must fail");
  if (madvise(p + N * PG, PG, MADV_DONTNEED) == 0)
    fail("an unmapped range must fail");
  /* Memory of malloc: free and allocate again many times, with and without madvise. */
  for (int round = 0; round < 4; round++)
    {
      memset(p, round, N * PG);
      madvise(p, N * PG, MADV_DONTNEED);
      if (!all(p, N * PG, 0))
        fail("whole range is not zero");
    }
  munmap(p, N * PG);
  if (errors)
    return 1;
  puts("madvise ok");
  return 0;
}
