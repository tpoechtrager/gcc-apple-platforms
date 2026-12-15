/* setjmp and longjmp keep the callee saved registers and the stack, and return the value. */
#include <setjmp.h>
static jmp_buf jb;
static double keep(int n)
{
  volatile double d = 2.5;
  volatile int k = 0;
  if (setjmp(jb) == 0)
    {
      k = 7;
      d = d * n;
      longjmp(jb, 9);
    }
  return d + k;
}
int main(void)
{
  volatile int a = 1, b = 2, c = 3;
  int r = (int) keep(4);
  if (r != 17) return 1;
  if (a + b + c != 6) return 2;
  return 0;
}
