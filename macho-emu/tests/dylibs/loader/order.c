/* main needs liba and libb, liba needs libc: dyld loads liba, libb, then libc. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
uint32_t _dyld_image_count (void);
const char *_dyld_get_image_name (uint32_t);
int a (void);
int b (void);
int main (void)
{
  uint32_t n = _dyld_image_count ();
  for (uint32_t i = 1; i + 1 < n; i++)
    {
      const char *s = strrchr (_dyld_get_image_name (i), '/');
      printf ("%s%s", i > 1 ? " " : "", s ? s + 1 : _dyld_get_image_name (i));
    }
  printf ("\n");
  return a () + b () == 2 ? 0 : 1;
}
