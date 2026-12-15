#include <stdio.h>
int main(int argc, char **argv)
{
  volatile float a = 1.5f, b = 2.25f;
  volatile double c = 1e10;
  (void) argv;
  return (int) (a * b * 100 + c / 1e9) - 347;
}
