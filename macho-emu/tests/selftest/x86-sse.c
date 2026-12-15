/* SSE and x87: double and float arithmetic, a vector of four floats, long double, conversions. */
#include <math.h>
typedef float v4 __attribute__((vector_size(16)));
int main(void)
{
  volatile double d = 2.5;
  volatile float f = 1.5f;
  volatile long double l = 3.25L;
  v4 a = {1, 2, 3, 4}, b = {10, 20, 30, 40};
  v4 c = a * b + a;
  if (c[0] != 11 || c[3] != 164) return 1;
  if (d * 4 != 10.0 || f * 2 != 3.0f) return 2;
  if (l * 4 != 13.0L || (double) l != 3.25) return 3;
  if ((long long) (d * 1e10) != 25000000000LL) return 4;
  if (sqrt(d * 10) != 5.0 || (int) (f + 0.7f) != 2) return 5;
  volatile unsigned long long u = 0xfedcba9876543210ULL;
  if ((long double) u < 1.8e19L) return 6;
  if ((double) u != 18364758544493064720.0) return 7;
  return 0;
}
