/* armv7k code divides with sdiv and udiv (Cortex-A7). */
int main (void)
{
  volatile int a = -100, b = 7;
  volatile unsigned c = 100, d = 7;
  return a / b == -14 && c / d == 14 ? 0 : 1;
}
