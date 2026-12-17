/* A block with "..." gets the arguments of the "...".  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <stdarg.h>
extern void abort (void);

int
main (void)
{
  int k = 100;
  int (^b) (int, ...) = ^int (int n, ...)
    {
      va_list ap;
      va_start (ap, n);
      int s = k;
      for (int i = 0; i < n; i++)
	s += va_arg (ap, int);
      va_end (ap);
      return s;
    };
  if (b (3, 1, 2, 3) != 106)
    abort ();
  return 0;
}
