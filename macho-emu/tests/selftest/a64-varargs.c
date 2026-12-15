/* Variable arguments: on Darwin arm64 they are all on the stack. The callee sums what it reads. */
#include <stdarg.h>
#include <stdio.h>
static long long sum(int n, ...)
{
  va_list ap;
  long long s = 0;
  int i;
  va_start(ap, n);
  for (i = 0; i < n; i++)
    {
      int kind = i % 3;
      if (kind == 0) s += va_arg(ap, int);
      else if (kind == 1) s += va_arg(ap, long long);
      else s += (long long) va_arg(ap, double);
    }
  va_end(ap);
  return s;
}
int main(void)
{
  if (sum(6, 1, 2LL, 3.0, 4, 5LL, 6.0) != 21) return 1;
  if (sum(1, 9) != 9) return 2;
  printf("%d %s %.1f\n", 1, "two", 3.0);
  return 0;
}
