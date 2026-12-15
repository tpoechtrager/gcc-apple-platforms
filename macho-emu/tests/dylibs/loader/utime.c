/* utimensat with Darwin's UTIME_OMIT and UTIME_NOW; their tv_sec does not count. */
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#ifndef AT_FDCWD
#define AT_FDCWD -2
#endif
#ifndef UTIME_NOW
#define UTIME_NOW -1
#define UTIME_OMIT -2
#endif
int utimensat (int, const char *, const struct timespec[2], int);
int main (int argc, char **argv)
{
  struct stat st;
  struct timespec t1[2] = { { 5, UTIME_OMIT }, { 1000000, 0 } };
  struct timespec t2[2] = { { 2000000, 0 }, { 5, UTIME_OMIT } };
  struct timespec t3[2] = { { 5, UTIME_NOW }, { 5, UTIME_NOW } };
  if (argc < 2 || utimensat (AT_FDCWD, argv[1], t1, 0) || stat (argv[1], &st))
    return 2;
  long a0 = (long) st.st_atime;
  printf ("%d", st.st_mtime == 1000000 && a0 > 1000000000);
  if (utimensat (AT_FDCWD, argv[1], t2, 0) || stat (argv[1], &st))
    return 3;
  printf (" %d", st.st_atime == 2000000 && st.st_mtime == 1000000);
  if (utimensat (AT_FDCWD, argv[1], t3, 0) || stat (argv[1], &st))
    return 4;
  printf (" %d\n", st.st_atime > 1000000000 && st.st_mtime > 1000000000);
  return 0;
}
